#include "Episodes/LevelBuild.h"
#include "Episodes/ThingSource.h"
#include "Jazz1/Formats/BroughtArt.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Support/Jazz1Game.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <map>
#include <set>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 ThingX = 120;
	constexpr int32 ThingY = 30;
	constexpr uint8 Ground = 1;

	std::size_t TileAt(int32 X, int32 Y) { return static_cast<std::size_t>(X * LevelRows + Y); }

	/** A long floor with nothing on it, and somebody to the left of where the thing will be. */
	void MakeArena(FLevel& Level, bool bIsWet)
	{
		constexpr int32 Away = 9;
		constexpr int32 TileSize = 32;
		Level.Grid.fill(0);
		Level.Masks[0].fill(0);
		Level.Masks[Ground].fill(0xff);
		for (int32 X = 0; X < LevelColumns; ++X)
		{
			Level.Grid[TileAt(X, ThingY + 1)] = Ground;
		}
		Level.StartColumn = static_cast<int16>((ThingX - Away) * TileSize / PixelsPerColumn);
		Level.StartY = ThingY * TileSize;
		// Nor is there a moon.
		Level.View = 0;
		Level.WaterY = bIsWet ? int16{(ThingY - 4) * TileSize} : int16{9999};
		std::ranges::for_each(Level.Events, [](FEvent& Event) { Event.Difficulty = 0; });
	}

	/** All that a level was brought from another, in one that has nothing else in it. */
	struct FTravel
	{
		FLevel Home;
		FLevel Goal;
		/** What was a number at home is this one now. */
		std::map<int32, uint8> Numbers;
	};

	std::string NameOf(int32 World, int32 Number) { return "jazz1/" + LevelFile(World, Number); }

	FTravel Travel(const FGameFolder& Folder, int32 World, int32 Number, const std::string& Goal)
	{
		FTravel Done;
		const TResult<FLevel> Home = ReadLevel(Folder.Read(LevelFile(World, Number)).Value(), Number, World);
		REQUIRE(Home);
		Done.Home = Home.Value();
		std::string Lines = "from = \"" + Goal + "\"\nbegins = \"empty\"\n";
		std::string Cells = "[events]\n10:";
		for (int32 Event = 1; Event < 0x7a; ++Event)
		{
			Lines += "thing." + std::to_string(127 + Event) + " = \"" + NameOf(World, Number) + "/" + std::to_string(Event) + "\"\n";
			Cells += " " + std::to_string(127 + Event);
		}
		Lines += Cells + "\n";
		const Episodes::FLevelText Text(std::span(reinterpret_cast<const uint8*>(Lines.data()), Lines.size()));
		TResult<Episodes::FFirstBuild> Build = Episodes::BuildFirst(Folder, Text);
		REQUIRE(Build);
		Done.Goal = std::move(Build.Value().Level);
		for (int32 Event = 1; Event < 0x7a; ++Event)
		{
			if (const auto There = static_cast<uint8>((Done.Goal.Grid[TileAt(Event - 1, 10)] & Tile::EventMask) >> 8); There != 0)
			{
				Done.Numbers.emplace(Event, There);
			}
		}
		CHECK(static_cast<int32>(Done.Numbers.size()) == 0x79 - Build.Value().Unread);
		return Done;
	}

	/** Sprites of two worlds by their pictures, whatever their numbers are. */
	class FAlike
	{
	public:
		FAlike(const FPlayWorld& InOne, const FPlayWorld& InOther) : One(InOne), Other(InOther) {}

		bool operator()(int32 A, int32 B)
		{
			const auto [Known, bIsNew] = Seen.try_emplace({A, B}, false);
			if (bIsNew)
			{
				const FSprite& First = One.Sprites.Sprites[static_cast<std::size_t>(A)];
				const FSprite& Second = Other.Sprites.Sprites[static_cast<std::size_t>(B)];
				Known->second = First.Columns == Second.Columns && First.Rows == Second.Rows && First.Pixels == Second.Pixels;
			}
			return Known->second;
		}

	private:
		const FPlayWorld& One;
		const FPlayWorld& Other;
		std::map<std::pair<int32, int32>, bool> Seen;
	};

	struct FRun
	{
		FRun(const FPlayWorld& InWorld, const FProgramTables& Tables, uint8 Thing, uint16 Seed) : World(std::make_unique<FPlayWorld>(InWorld))
		{
			World->Level.Grid[TileAt(ThingX, ThingY)] = static_cast<uint16>(Thing << 8);
			World->SetView(640, 400, true);
			StartGame(*State, EDifficulty::Medium, Tables.BlastAnimation, Seed);
			StartLevel(*World, *State);
		}
		void Step() { StepPlay(*World, *State, {0, false}, *Output); }
		std::vector<std::string> Sounds() const
		{
			std::vector<std::string> Names;
			for (int32 Index = 0; Index < Output->SoundCount; ++Index)
			{
				const std::string& Name = World->Level.SoundNames[Output->Sounds[static_cast<std::size_t>(Index)].Sound - std::size_t{1}];
				if (!Name.empty() && !IsWithoutRoom(Name))
				{
					Names.push_back(Name);
				}
			}
			return Names;
		}
		/** All but the player's, who may look otherwise in another world. */
		std::vector<FPicture> Pictures() const
		{
			constexpr int32 EndOfPlayer = 905;
			std::vector<FPicture> Seen(Output->Pictures.begin(), Output->Pictures.begin() + Output->PictureCount);
			std::erase_if(Seen, [](const FPicture& Picture) { return Picture.Column < EndOfPlayer; });
			return Seen;
		}

		/** No place was left in the other level for some of the sounds, so that they are not heard there. */
		std::vector<std::string> Unheard;
		bool IsWithoutRoom(const std::string& Name) const { return std::ranges::find(Unheard, Name) != Unheard.end(); }

		std::unique_ptr<FPlayWorld> World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		std::unique_ptr<FPlayOutput> Output = std::make_unique<FPlayOutput>();
	};

	/** The first step in which the two are not the same; -1 where none is. */
	int32 FirstApart(FRun& One, FRun& Other, FAlike& Alike, int32 Steps, int32& Seen)
	{
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			One.Step();
			Other.Step();
			const std::vector<FPicture> Shown = One.Pictures();
			const std::vector<FPicture> There = Other.Pictures();
			const bool bAlike = std::ranges::equal(Shown, There, [&Alike](const FPicture& A, const FPicture& B)
				{ return A.Column == B.Column && A.Y == B.Y && A.Shift == B.Shift && A.Mode == B.Mode && A.Kind == B.Kind && (A.Kind != EPicture::Sprite || Alike(A.Sprite, B.Sprite)); });
			const auto AreAlike = [](const FObject& A, const FObject& B) { return A.X == B.X && A.Y == B.Y && A.Direction == B.Direction && A.Frame == B.Frame && A.Health == B.Health && A.ShotTimer == B.ShotTimer; };
			if (!bAlike || !std::ranges::equal(One.State->Objects, Other.State->Objects, AreAlike) || One.Sounds() != Other.Sounds() || One.State->Player.Health != Other.State->Player.Health
				|| One.State->Player.Column != Other.State->Player.Column || One.State->Player.Y != Other.State->Player.Y)
			{
				return Step;
			}
			Seen += static_cast<int32>(Shown.size());
		}
		return -1;
	}
}

TEST_CASE("Where a thing is from is written and read again", "[Episodes]")
{
	const Episodes::FThingSource Source{{EEdition::HolidayHare95, "level0.050"}, 45};
	const std::string Text = Episodes::WriteSource(Source);
	CHECK(Text.ends_with("/level0.050/45"));
	CHECK(Episodes::ReadSource(Text) == Source);
	for (const std::string_view Wrong : {"", "jazz1/level0.000", "jazz1/level0.000/", "jazz1/level0.000/128", "jazz1/level0.000/-1", "jazz2/castle1.j2l/5", "/level0.000/5"})
	{
		CAPTURE(Wrong);
		CHECK_FALSE(Episodes::ReadSource(Wrong).has_value());
	}
	Episodes::FLevelText Lines;
	Episodes::WriteSources({{128, Source}, {131, {{EEdition::Jazz1, "level1.002"}, 7}}}, Lines);
	const Episodes::FThingSources Read = Episodes::ReadSources(Episodes::FLevelText(Lines.Write("")));
	REQUIRE(Read.size() == 2);
	CHECK(Read.at(128) == Source);
	CHECK(Read.at(131).Number == 7);
	Episodes::WriteSources({{131, Source}}, Lines);
	CHECK(Episodes::ReadSources(Lines).size() == 1);
}

TEST_CASE("What a level was brought from others does all that it does at home", "[Episodes][Jazz1][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Steps = 200;
	const int32 World = GENERATE(0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 50, 51, 52);
	CAPTURE(World);
	const std::string Goal = World == 0 ? "jazz1/level0.003" : "jazz1/level0.000";
	FTravel Done = Travel(Game.Folder, World, 0, Goal);
	CHECK(Done.Numbers.size() > 1);
	MakeArena(Done.Home, Done.Home.HasWater());
	MakeArena(Done.Goal, false);
	// All else that the two levels have of their own.
	Done.Goal.Background = Done.Home.Background;
	Done.Goal.WaterY = Done.Home.WaterY;
	Done.Goal.Physics = Done.Home.Physics;
	Done.Goal.IdleLimit = Done.Home.IdleLimit;
	Done.Goal.JumpSpeed = Done.Home.JumpSpeed;
	const TResult<FPlayWorld> Home = LoadPlayWorld(Game.Folder, Game.Tables, Done.Home, World, 0);
	const TResult<FPlayWorld> There = LoadPlayWorld(Game.Folder, Game.Tables, Done.Goal, World == 0 ? 3 : 0, 0);
	REQUIRE(Home);
	REQUIRE(There);
	FAlike Alike(Home.Value(), There.Value());
	int32 Seen = 0;
	for (const auto& [Number, Now] : Done.Numbers)
	{
		const FEvent& Event = Done.Home.Events[static_cast<std::size_t>(Number)];
		CAPTURE(Number, int32{Now}, int32{Event.Kind}, int32{Event.Behaviour});
		FRun AtHome(Home.Value(), Game.Tables, static_cast<uint8>(Number), 77);
		FRun Away(There.Value(), Game.Tables, Now, 77);
		std::ranges::copy_if(Done.Home.SoundNames, std::back_inserter(AtHome.Unheard),
			[&Done](const std::string& Name) { return std::ranges::find(Done.Goal.SoundNames, Name) == Done.Goal.SoundNames.end(); });
		CHECK(FirstApart(AtHome, Away, Alike, Steps, Seen) == -1);
	}
	CHECK(Seen > Steps * static_cast<int32>(Done.Numbers.size()) / 2);
}

TEST_CASE("A level goes without what it has no room for, and what the player does not have", "[Episodes][Jazz1][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Episodes::FLevelHead Head;
	Head.Model = {EEdition::Jazz1, "level0.000"};
	Episodes::FThingSources Sources;
	constexpr std::array Worlds{1, 2, 4, 5, 6, 8};
	for (uint32 Thing = Episodes::FirstBroughtThing; Thing <= Episodes::LastBroughtThing; ++Thing)
	{
		Sources[Thing] = {{EEdition::Jazz1, LevelFile(Worlds[Thing % Worlds.size()], 0)}, static_cast<int32>(Thing / Worlds.size())};
	}
	const std::set<uint32> Some = Episodes::FindRoom(Folder, Head, Sources);
	CHECK(Some.size() > 30);
	CHECK(Some.size() < Sources.size());
	// Who came first stays when others come.
	Episodes::FThingSources Few(Sources.begin(), std::next(Sources.begin(), 20));
	const std::set<uint32> First = Episodes::FindRoom(Folder, Head, Few);
	CHECK(std::ranges::includes(Some, First));

	const Episodes::FThingSource Holiday{{EEdition::HolidayHare95, "level0.050"}, 1};
	Few = {{128, {{EEdition::Jazz1, "level0.099"}, 5}}, {129, Holiday}, {130, Few.rbegin()->second}};
	CHECK(Episodes::FindRoom(Folder, Head, Few) == std::set<uint32>{130});
	if (const FInstalledEdition* const Short = Tests::PlayerGames().Find(EEdition::HolidayHare95))
	{
		CHECK(Episodes::FindRoom(Folder, Head, Few, [Short](EEdition) { return std::optional(*Short); }) == std::set<uint32>{129, 130});
	}
}

TEST_CASE("What a level was brought keeps the colours of its world", "[Episodes][Jazz1][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Medivo = 2;
	FTravel Done = Travel(Game.Folder, Medivo, 0, "jazz1/level0.000");
	REQUIRE(Done.Goal.Brought != nullptr);
	REQUIRE(Done.Goal.Brought->Colours.size() == 1);
	const TResult<FBlocks> Blocks = LoadBlocks(Game.Folder, BlocksOf(Done.Home, Medivo));
	REQUIRE(Blocks);
	CHECK((Done.Goal.Brought->Colours.front() == Blocks->Colours));
	// On the display each of a colour's parts has eight bits and not six.
	FColourSet Lit = Blocks->Colours;
	std::ranges::for_each(Lit, [](FColour& Colour) { std::ranges::for_each(Colour, [](uint8& Part) { Part = static_cast<uint8>(Part << 2 | Part >> 4); }); });
	MakeArena(Done.Goal, false);
	const TResult<FPlayWorld> World = LoadPlayWorld(Game.Folder, Game.Tables, Done.Goal, 0, 0);
	REQUIRE(World);
	// Those of its own world it is shown in, all others in the level's.
	int32 InOwn = 0;
	for (const auto& [Number, Now] : Done.Numbers)
	{
		FRun Run(World.Value(), Game.Tables, Now, 77);
		const TResult<FPlayArt> Art = LoadPlayArt(Game.Folder, *Run.World);
		REQUIRE(Art);
		FPlayPicture Picture(*Run.World, Art.Value());
		Picture.Begin(*Run.State, std::nullopt);
		constexpr int32 UntilAllIsLit = 80;
		for (int32 Step = 0; Step < UntilAllIsLit; ++Step)
		{
			Run.Step();
			Picture.Step(*Run.State, *Run.Output);
		}
		const FFrame& Frame = Picture.Latest();
		for (const FFrameItem& Item : Frame.Items)
		{
			if (Item.Ink.Colours < FBroughtColours::First)
			{
				continue;
			}
			CHECK(Item.Ink.Colours == FBroughtColours::First);
			REQUIRE(Item.Ink.Colours < Frame.Colours.size());
			CHECK((Frame.Colours[Item.Ink.Colours] == Lit));
			++InOwn;
		}
	}
	CHECK(InOwn > 0);
}
