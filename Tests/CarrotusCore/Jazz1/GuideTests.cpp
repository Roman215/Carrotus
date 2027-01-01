#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Jazz1/Play/ThingsLeft.h"
#include "Presentation/GuideArrows.h"
#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <set>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	using EKind = FThingLeft::EKind;

	std::vector<FThingLeft> LeftIn(const Tests::FGuestLevel& Visit, const FGuideWishes& Wishes = FGuideWishes::Everything())
	{
		std::vector<FThingLeft> Left;
		FindThingsLeft(Visit.World.Value(), *Visit.State, Wishes, Left);
		return Left;
	}

	std::ptrdiff_t CountOf(const std::vector<FThingLeft>& Left, EKind Kind)
	{
		return std::ranges::count(Left, Kind, &FThingLeft::Kind);
	}

	struct FWay
	{
		double X;
		double Y;

		double Length() const { return std::hypot(X, Y); }
		/** How far it is to turn from one way to the other. */
		double AngleTo(const FWay& Other) const { return std::abs(std::remainder(std::atan2(Y, X) - std::atan2(Other.Y, Other.X), 2.0 * std::numbers::pi)); }
	};

	/** A level that is played alone and shows what is left in it. */
	struct FGuidedLevel
	{
		FGuidedLevel(const Tests::FJazz1Game& Game, int32 World, int32 Number, std::shared_ptr<IGuest> Guest = nullptr)
			: Visit(Game, World, Number, std::move(Guest)), Art(LoadPlayArt(Game.Folder, Visit.World.Value()).Value()), Picture(Visit.World.Value(), Art)
		{
			Picture.SetGuest(*Visit.State, Visit.Guest.get());
			Picture.ShowWhatIsLeft(*Visit.State, FGuideWishes::Everything());
			Picture.Begin(*Visit.State);
		}

		void Step(int32 Keys, int32 Count)
		{
			for (; Count > 0; --Count)
			{
				Visit.Step(Keys);
				Picture.Step(*Visit.State, *Visit.Output);
			}
		}

		std::vector<FFrameItem> Arrows() const
		{
			std::vector<FFrameItem> Found;
			std::ranges::copy_if(Picture.Latest().Items, std::back_inserter(Found), [](const FFrameItem& Item) { return Item.Ink.Colours == ColoursOfGuide; });
			return Found;
		}

		/** The way from the player's middle to a place of the level. */
		FWay WayTo(int32 X, int32 Y) const { return {static_cast<double>(X - Visit.State->Player.X - 16), static_cast<double>(Y - Visit.State->Player.Y - 16)}; }

		Tests::FGuestLevel Visit;
		FPlayArt Art;
		FPlayPicture Picture;
	};
}

TEST_CASE("What is left at first is what each level of the first game counts for its sums", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	int32 Levels = 0;
	int32 Exact = 0;
	for (int32 World = 0; World < 60; ++World)
	{
		for (int32 Number = 0; Number < 4 && LoadPlayWorld(Game.Folder, Game.Tables, World, Number); ++Number)
		{
			CAPTURE(World, Number);
			Tests::FGuestLevel Visit(Game, World, Number, nullptr);
			const FLevel& Level = Visit.World.Value().Level;
			const std::vector<FThingLeft> Left = LeftIn(Visit);
			// Where only its boss counts, that is what is left once all else is taken.
			const bool bOnlyBoss = Level.Enemies[0] == 1 && CountOf(Left, EKind::Enemy) == 0;
			++Levels;
			Exact += CountOf(Left, EKind::Item) == Level.Items && (bOnlyBoss || CountOf(Left, EKind::Enemy) == Level.Enemies[0]) ? 1 : 0;
			CHECK(CountOf(Left, EKind::Item) >= Level.Items);
			for (const FThingLeft& Thing : Left)
			{
				REQUIRE(Thing.Box.Width > 0);
			}
		}
	}
	// The makers counted by hand, it seems: some levels have a few more than they say.
	CHECK(Levels > 60);
	CHECK(Exact >= Levels - 8);
}

TEST_CASE("Of a kind the level has its full count of nothing is left, and its boss comes last", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	Tests::FGuestLevel First(Game, 0, 0, nullptr);
	First.State->Player.Items = First.World.Value().Level.Items;
	CHECK(CountOf(LeftIn(First), EKind::Item) == 0);
	CHECK(CountOf(LeftIn(First), EKind::Enemy) == First.World.Value().Level.Enemies[0]);
	First.State->Player.Kills = First.World.Value().Level.Enemies[0];
	CHECK(LeftIn(First).empty());

	Tests::FGuestLevel Last(Game, 0, 2, nullptr);
	CHECK(CountOf(LeftIn(Last), EKind::Boss) == 0);
	Last.State->Player.Items = Last.World.Value().Level.Items;
	CHECK(CountOf(LeftIn(Last), EKind::Boss) == 1);
	Last.State->Player.Kills = 1;
	CHECK(LeftIn(Last).empty());
}

TEST_CASE("An arrow goes around the player all through a level and points to what is nearest", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const auto& [World, Number] : {std::pair{0, 0}, std::pair{1, 0}, std::pair{12, 1}, std::pair{31, 0}})
	{
		CAPTURE(World, Number);
		FGuidedLevel Level(Game, World, Number);
		std::optional<FWay> Before;
		double Turned = 0.0;
		for (int32 Count = 0; Count < 600 && Level.Visit.Player().Dying == 0; ++Count)
		{
			Level.Step(PlayKey::Right | (Count % 30 < 10 ? PlayKey::Jump : 0), 1);
			const std::vector<FFrameItem> Arrows = Level.Arrows();
			REQUIRE(Arrows.size() == 1);
			const FWay Now = Level.WayTo(Arrows[0].X, Arrows[0].Y);
			REQUIRE(std::abs(Now.Length() - 32.0) < 1.0);
			// It goes around instead of leaping; a whole pixel to either side is less than so much of a turn.
			REQUIRE((!Before || Now.AngleTo(*Before) < 0.25));
			Turned += Before ? Now.AngleTo(*Before) : 0.0;
			Before = Now;
		}
		CHECK(Turned > 1.0);

		Level.Step(0, 60);
		const std::vector<FThingLeft> Left = LeftIn(Level.Visit);
		const auto WayTo = [&Level](const FThingLeft& Thing) { return Level.WayTo(Thing.Box.X + Thing.Box.Width / 2, Thing.Box.Y + Thing.Box.Height / 2); };
		REQUIRE(Level.Arrows().size() == 1);
		const FWay Shown = Level.WayTo(Level.Arrows()[0].X, Level.Arrows()[0].Y);
		const double Least = WayTo(*std::ranges::min_element(Left, {}, [&](const FThingLeft& Thing) { return WayTo(Thing).Length(); })).Length();
		CHECK(std::ranges::any_of(Left, [&](const FThingLeft& Thing) { return WayTo(Thing).Length() < Least + 26.0 && WayTo(Thing).AngleTo(Shown) < 0.1; }));
	}
}

TEST_CASE("Each level of the first game can be left by a sign, a way to a secret level or its boss", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	int32 Secrets = 0;
	for (int32 World = 0; World < 60; ++World)
	{
		for (int32 Number = 0; Number < 4 && LoadPlayWorld(Game.Folder, Game.Tables, World, Number); ++Number)
		{
			CAPTURE(World, Number);
			const Tests::FGuestLevel Visit(Game, World, Number, nullptr);
			std::vector<FThingLeft> Ways;
			FindWaysOut(Visit.World.Value(), *Visit.State, Ways);
			// No other level leads to that one, and it has no end.
			CHECK(Ways.empty() == (World == 2 && Number == 2));
			CHECK(Ways.size() <= 2);
			Secrets += Ways.size() == 2 ? 1 : 0;
		}
	}
	CHECK(Secrets == 10);
}

TEST_CASE("Once nothing is left an arrow of another colour points to each way out", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FGuidedLevel Level(Game, 0, 1);
	Level.Step(0, 5);
	REQUIRE(Level.Arrows().size() == 1);
	const FFrameItem Before = Level.Arrows()[0];
	Level.Visit.State->Player.Items = Level.Visit.World.Value().Level.Items;
	Level.Visit.State->Player.Kills = Level.Visit.World.Value().Level.Enemies[0];
	Level.Step(0, 1);
	REQUIRE(Level.Arrows().size() == 2);
	CHECK(Level.Arrows()[0].Ink.Set != Before.Ink.Set);
	CHECK(Level.Arrows()[0].Ink == Level.Arrows()[1].Ink);
	CHECK(Level.Arrows()[0].Key != Level.Arrows()[1].Key);
	// They come out of the one that was there.
	const auto WayOf = [&Level](const FFrameItem& Item) { return Level.WayTo(Item.X, Item.Y); };
	CHECK(WayOf(Level.Arrows()[0]).AngleTo(WayOf(Before)) < 0.25);
	CHECK(WayOf(Level.Arrows()[1]).AngleTo(WayOf(Before)) < 0.25);

	Level.Step(0, 60);
	std::vector<FThingLeft> Ways;
	FindWaysOut(Level.Visit.World.Value(), *Level.Visit.State, Ways);
	REQUIRE(Ways.size() == 2);
	for (std::size_t Index = 0; Index < Ways.size(); ++Index)
	{
		const Carrotus::FBox& Box = Ways[Index].Box;
		CHECK(WayOf(Level.Arrows()[Index]).AngleTo(Level.WayTo(Box.X + Box.Width / 2, Box.Y + Box.Height / 2)) < 0.1);
	}
}

TEST_CASE("Each kind the first game's guide can show is there without the others", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FGuidedLevel Level(Game, 0, 1);
	FPlayer& Player = Level.Visit.State->Player;
	const FLevel& File = Level.Visit.World.Value().Level;
	const auto ShowsOnly = [&](const FGuideWishes& Wishes, EGuided Guided, std::size_t Count) {
		Level.Picture.ShowWhatIsLeft(*Level.Visit.State, Wishes);
		CHECK(Level.Picture.IsOutdated());
		Level.Step(0, 1);
		CHECK(Level.Arrows().size() == Count);
		CHECK(std::ranges::all_of(Level.Arrows(), [Guided](const FFrameItem& Arrow) { return Arrow.Ink.Set == static_cast<uint8>(Guided); }));
	};
	constexpr FGuideWishes Enemies{.bEnemies = true};
	constexpr FGuideWishes Items{.bItems = true};
	Level.Step(0, 5);
	CHECK(CountOf(LeftIn(Level.Visit, Enemies), EKind::Item) == 0);
	CHECK(CountOf(LeftIn(Level.Visit, Enemies), EKind::Enemy) == CountOf(LeftIn(Level.Visit), EKind::Enemy));
	CHECK(CountOf(LeftIn(Level.Visit, Items), EKind::Enemy) == 0);
	CHECK(CountOf(LeftIn(Level.Visit, Items), EKind::Item) == CountOf(LeftIn(Level.Visit), EKind::Item));
	ShowsOnly(Enemies, EGuided::Enemy, 1);
	ShowsOnly(Items, EGuided::Item, 1);
	// The ways out are there at once if nothing else is wished for, else after it.
	ShowsOnly({.bWaysOut = true}, EGuided::Exit, 2);
	ShowsOnly({.bItems = true, .bWaysOut = true}, EGuided::Item, 1);
	Player.Items = File.Items;
	ShowsOnly(FGuideWishes::Everything(), EGuided::Enemy, 1);
	ShowsOnly({.bItems = true, .bWaysOut = true}, EGuided::Exit, 2);
	ShowsOnly(Items, EGuided::Item, 0);

	// Who looks for enemies alone is led to the boss, whatever else lies around.
	Tests::FGuestLevel Last(Game, 0, 2, nullptr);
	CHECK(CountOf(LeftIn(Last), EKind::Item) > 0);
	CHECK(CountOf(LeftIn(Last, Enemies), EKind::Boss) == 1);
	CHECK(CountOf(LeftIn(Last, Items), EKind::Boss) == 0);
}

TEST_CASE("No arrow and no spark is taken for who plays on the way to the next step", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const EHero Hero = GENERATE(EHero::Spaz, EHero::Lori, EHero::SecondJazz);
	CAPTURE(static_cast<int32>(Hero));
	FGuidedLevel Level(Game, 0, 1, Tests::OpenAny(Hero));
	Level.Visit.State->Player.Items = Level.Visit.World.Value().Level.Items;
	Level.Visit.State->Player.Kills = Level.Visit.World.Value().Level.Enemies[0];
	std::size_t MostSparks = 0;
	for (int32 Step = 0; Step < 600; ++Step)
	{
		// Tapping it on the spot winds up a dash.
		Level.Step(Step % 8 < 4 && Step % 200 < 120 ? PlayKey::Run : 0, 1);
		std::set<std::pair<uint8, uint32>> Keys;
		std::size_t Sparks = 0;
		for (const FFrameItem& Item : Level.Picture.Latest().Items)
		{
			if (Item.Key != 0)
			{
				CAPTURE(Step, Item.Key);
				REQUIRE(Keys.emplace(Item.Layer, Item.Key).second);
			}
			Sparks += Item.Kind == EFrameItem::Fill && Item.Ink.Colours == IGuest::OwnColours ? 1 : 0;
		}
		MostSparks = std::max(MostSparks, Sparks);
	}
	CHECK(Level.Arrows().size() == 2);
	CHECK(MostSparks > 4);
}

TEST_CASE("Nothing of the guide is there unless it is wanted, nor once the level is over", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FGuidedLevel Level(Game, 0, 0);
	Level.Step(0, 5);
	CHECK(Level.Arrows().size() == 1);
	Level.Picture.ShowWhatIsLeft(*Level.Visit.State, {});
	CHECK(Level.Picture.IsOutdated());
	Level.Step(0, 1);
	CHECK(Level.Arrows().empty());
	Level.Picture.ShowWhatIsLeft(*Level.Visit.State, FGuideWishes::Everything());
	Level.Step(0, 1);
	CHECK(Level.Arrows().size() == 1);
	Level.Visit.State->End.Phase = EEndPhase::Counted;
	Level.Step(0, 1);
	CHECK(Level.Arrows().empty());
}
