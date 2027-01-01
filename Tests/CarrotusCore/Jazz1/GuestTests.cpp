#include "Jazz1/Picture/PlayPicture.h"
#include "Presentation/ImageSheet.h"
#include "Support/GuestVisit.h"
#include "Support/PlayedKeys.h"
#include "Shell/GameShell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::Flat;
using Tests::FGuestLevel;
using Tests::SecondHeroes;
using Tests::Invite;

namespace
{
	constexpr int32 LongestRise = 120;

	/** How far up it goes with these keys until it goes down again. */
	int32 HeightOfRise(FGuestLevel& Visit, int32 Keys)
	{
		const int32 Ground = Visit.Player().Y;
		int32 Top = Ground;
		for (int32 Step = 0; Step < LongestRise && Visit.Player().Y <= Top; ++Step)
		{
			Top = Visit.Player().Y;
			Visit.Step(Keys);
		}
		return Ground - Top;
	}

	/** The same for a jump after so many steps to the right. */
	int32 HeightOfJump(FGuestLevel& Visit, int32 RunUp = 0)
	{
		Visit.Step(0, 150);
		Visit.Step(PlayKey::Right, RunUp);
		return HeightOfRise(Visit, PlayKey::Jump);
	}

	/** And when a spring or a cannon sends them up. */
	int32 HeightOfLaunch(FGuestLevel& Visit, int32 Launch)
	{
		Visit.Step(0, 150);
		Visit.State->Player.JumpLeft = static_cast<int16>(-Launch);
		Visit.State->Player.bJumping = false;
		Visit.State->Player.Y = static_cast<int16>(Visit.State->Player.Y - 4);
		return HeightOfRise(Visit, 0);
	}

	/** The same in the game they come from. */
	int32 HeightAtHome(const Tests::FJazz2Game& Game, EHero Hero)
	{
		const Jazz2::FPlayWorld World = Tests::LoadLevel(Game, "castle1");
		const auto State = std::make_unique<Jazz2::FPlayState>();
		Jazz2::FPlayOutput Output;
		const Jazz2::FEntrant Entrant{Hero == EHero::Spaz ? Jazz2::Character::Spaz : Hero == EHero::Lori ? Jazz2::Character::Lori : Jazz2::Character::Jazz};
		Jazz2::BeginLevel(World, *State, std::span(&Entrant, 1));
		Jazz2::FPlayerInput Input;
		const auto Step = [&] { Jazz2::StepGame(World, *State, Output, std::span(&Input, 1)); };
		for (int32 Count = 0; Count < 150; ++Count)
		{
			Step();
		}
		const int32 Ground = State->Players[0].Y;
		int32 Top = Ground;
		Input.bJump = true;
		for (int32 Count = 0; Count < LongestRise; ++Count)
		{
			Step();
			Top = std::min(Top, State->Players[0].Y);
		}
		return (Ground - Top) >> 16;
	}

	/** The first place outside the level that somebody with these keys gets to, as step, column and row of pixels. */
	std::optional<std::array<int32, 3>> FindOutside(FGuestLevel& Visit, const std::vector<uint16>& Keys)
	{
		constexpr int32 LastX = (LevelColumns - 1) * 32;
		constexpr int32 Deepest = LevelRows * 32;
		// The body of who has lost a life is the first game's to move, and gets a pixel above the level.
		constexpr int32 Highest = -1;
		for (std::size_t Step = 0; Step < Keys.size() && !IsPlayOver(*Visit.State); ++Step)
		{
			// Now and then they run, which leads to their dashes and kicks.
			Visit.Step(Keys[Step] | (Step / 90 % 3 == 0 ? PlayKey::Run : 0));
			const FPlayer& Player = Visit.Player();
			if (Player.X < 0 || Player.X > LastX || Player.Y < Highest || Player.Y > Deepest)
			{
				return std::array{static_cast<int32>(Step), int32{Player.X}, int32{Player.Y}};
			}
		}
		return std::nullopt;
	}
}

TEST_CASE("Spaz and Lori walk, run and jump in the first game's levels", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const Tests::FJazz2Game SecondGame = Tests::OpenJazz2(EEdition::Jazz2);
	constexpr int32 RunUp = 100;
	FGuestLevel Standing(Game, 0, 0, nullptr);
	FGuestLevel Running(Game, 0, 0, nullptr);
	const int32 HeightOfJazz = HeightOfJump(Running, RunUp);
	REQUIRE(HeightOfJazz > HeightOfJump(Standing) + 30);
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		FGuestLevel Visit(Game, 0, 0, Invite(Hero));
		// What Jazz can jump on they can as well, and from standing; else they jump as high as at home.
		const int32 Wanted = std::max(HeightOfJazz, HeightAtHome(SecondGame, Hero));
		const int32 Height = HeightOfJump(Visit);
		CHECK(Height >= Wanted - 1);
		CHECK(Height <= Wanted + 1);
		for (const int32 Launch : {5, 11, 17})
		{
			CAPTURE(Launch);
			FGuestLevel Thrown(Game, 0, 0, Invite(Hero));
			FGuestLevel ThrownJazz(Game, 0, 0, nullptr);
			const int32 HeightOfThrow = HeightOfLaunch(ThrownJazz, Launch);
			const int32 Higher = HeightOfLaunch(Thrown, Launch) - HeightOfThrow;
			CHECK(Higher >= -1);
			// A spring lifts Jazz a step longer every other time, and guests always.
			CHECK(Higher <= std::min(Launch, 12) + 2);
		}

		Visit.Step(0, 100);
		const int32 Start = Visit.Player().X;
		Visit.Step(PlayKey::Right, 40);
		const int32 Walked = Visit.Player().X - Start;
		CHECK(Walked > 20);
		CHECK(Visit.Player().bFacesRight);
		Visit.Step(PlayKey::Left, 80);
		CHECK_FALSE(Visit.Player().bFacesRight);
		CHECK(Visit.Player().X < Start + Walked);
	}
}

TEST_CASE("Guests stand where the first game says so", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr FPoint AboveSlope{142 * 32, 29 * 32};
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto Stand = [&](EHero Hero, FPoint Place)
	{
		FGuestLevel Visit(Game, 0, 1, Invite(Hero));
		FPlayer& Player = Visit.State->Player;
		Player.X = Place.X;
		Player.Column = Place.X / 4;
		Player.Y = Place.Y;
		Visit.Step(0, 90);
		CHECK_FALSE(Player.bCanFall);
		return Player.Y;
	};
	const int16 WhereJazzStands = Stand(EHero::Jazz, Flat);
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		CHECK(Stand(Hero, Flat) == WhereJazzStands);
		// The broader body rests on the slope sooner.
		CHECK(Stand(Hero, AboveSlope) <= Stand(EHero::Jazz, AboveSlope));
	}
}

TEST_CASE("Guests go through the lowest ways of the first game's levels as Jazz does", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	// Between thin floors that lie a tile apart, which lead to and fro across the start of this level.
	constexpr FPoint RightEnd{33 * 32, 58 * 32 + 1};
	constexpr int32 LeftEnd = 64;
	for (const EHero Hero : {EHero::Jazz, EHero::Spaz, EHero::Lori, EHero::SecondJazz})
	{
		for (const int32 Higher : {0, 1, 2})
		{
			CAPTURE(static_cast<int32>(Hero), Higher);
			FGuestLevel Visit(Game, 10, 1, Invite(Hero));
			Visit.State->Player.X = RightEnd.X;
			Visit.State->Player.Column = RightEnd.X / 4;
			Visit.State->Player.Y = static_cast<int16>(RightEnd.Y - Higher);
			Visit.Step(PlayKey::Left, 280);
			CHECK(Visit.Player().X < LeftEnd);
		}
	}
}

TEST_CASE("Guests' shots leave the end of their weapons", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	struct FStance
	{
		const char* Name;
		int32 Keys;
		int32 Steps;
	};
	constexpr FStance Stances[] = {{"stands", 0, 1}, {"crouches", PlayKey::Down, 30}, {"walks", PlayKey::Right, 12}, {"jumps", PlayKey::Jump, 12}, {"walks to the left", PlayKey::Left, 6}};
	for (const EHero Hero : SecondHeroes)
	{
		const std::shared_ptr<IGuest> Guest = Invite(Hero);
		FImageSheet Sheet;
		Guest->PutOn(Sheet);
		for (const FStance& Stance : Stances)
		{
			for (uint8 Weapon = 0; Weapon < 4; ++Weapon)
			{
				CAPTURE(static_cast<int32>(Hero), Stance.Name, Weapon);
				FGuestLevel Visit(Game, 0, 1, Guest);
				Visit.State->Player.X = Flat.X;
				Visit.State->Player.Column = Flat.X / PixelsPerColumn;
				Visit.State->Player.Y = Flat.Y;
				const auto StepAlone = [&Visit](int32 Keys, int32 Steps)
				{
					for (int32 Left = Steps; Left > 0; --Left)
					{
						Visit.State->ObjectUsed.fill(0);
						Visit.Step(Keys);
					}
				};
				StepAlone(PlayKey::Right, 4);
				StepAlone(0, 600);
				Visit.State->Player.Weapon = Weapon;
				Visit.State->Player.Ammo[Weapon] = 10;
				StepAlone(Stance.Keys, Stance.Steps);
				StepAlone(Stance.Keys | PlayKey::Fire, 1);
				const auto Shot = std::ranges::find_if(Visit.State->Shots, [](const FShot& Each) { return Each.Sprite != 0; });
				REQUIRE(Shot != Visit.State->Shots.end());
				// The flash is shown where the weapon ends.
				std::vector<FFrameItem> Items;
				Guest->Show(Items);
				REQUIRE(Items.size() == 2);
				const FFrameItem& Flash = Items.back();
				const FSpriteSet& Sprites = Visit.World.Value().Sprites;
				const bool bRight = Visit.Player().bFacesRight;
				CHECK(bRight == (Shot->SpeedX > 0));
				const int32 NearEnd = (Shot->X - Shot->SpeedX + (bRight ? 0 : Sprites.Width(Shot->Sprite))) * PixelsPerColumn;
				CHECK(std::abs(NearEnd - Flash.X) <= 2 * PixelsPerColumn);
				CHECK(std::abs(Shot->Y - Shot->SpeedY + Sprites.Height(Shot->Sprite) / 2 - Flash.Y) <= 2);
			}
		}
	}
}

TEST_CASE("Guests' shots hit low things as Jazz's do", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	/** What crawls in the first level, twelve pixels high at the least. */
	constexpr std::size_t Crawler = 6;
	constexpr std::size_t Place = 0;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto Hits = [&](EHero Hero, uint8 Weapon, int32 Columns)
	{
		FGuestLevel Visit(Game, 0, 0, Invite(Hero));
		Visit.Step(0, 150);
		FPlayState& State = *Visit.State;
		State.Player.Weapon = Weapon;
		State.Player.Ammo[Weapon] = 10;
		State.ObjectUsed.fill(0);
		State.ObjectUsed[Place] = 1;
		FObject& Object = State.Objects[Place];
		Object = {};
		static_cast<FEvent&>(Object) = State.Events[Crawler];
		Object.Number = Crawler;
		Object.Direction = -1;
		Object.X = Object.HomeX = static_cast<int16>(State.Player.Column + Columns);
		Object.HomeY = State.Player.Y;
		Object.Y = static_cast<int16>(Object.HomeY + 32 - Visit.World.Value().Level.Animations[Object.AnimationLeft].Height);
		Object.TileX = static_cast<uint8>(Object.X / 8);
		Object.TileY = static_cast<uint8>(Object.Y / 32);
		const int8 Before = Object.Health;
		Visit.Step(PlayKey::Fire);
		for (int32 Step = 0; Step < 60 && State.ObjectUsed[Place] != 0 && Object.Health == Before; ++Step)
		{
			Visit.Step();
		}
		return State.ObjectUsed[Place] == 0 || Object.Health < Before;
	};
	for (const uint8 Weapon : {uint8{0}, uint8{1}, uint8{2}})
	{
		for (const int32 Columns : {10, 14, 20, 30})
		{
			CAPTURE(Weapon, Columns);
			const bool bJazzHits = Hits(EHero::Jazz, Weapon, Columns);
			CHECK((bJazzHits || Weapon == 2));
			for (const EHero Hero : SecondHeroes)
			{
				CAPTURE(static_cast<int32>(Hero));
				CHECK(Hits(Hero, Weapon, Columns) == bJazzHits);
			}
		}
	}
}

TEST_CASE("Guests stay within every level, wherever they are led", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr std::size_t Steps = 3000;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	int32 Levels = 0;
	for (const EHero Hero : SecondHeroes)
	{
		const std::shared_ptr<IGuest> Guest = Invite(Hero);
		for (int32 World = 0; World <= 52; ++World)
		{
			for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
			{
				CAPTURE(static_cast<int32>(Hero), World, Number);
				FGuestLevel Visit(Game, World, Number, Guest);
				CHECK(FindOutside(Visit, Tests::PlayedKeys(static_cast<uint32>(World * 8 + Number + 1), Steps)).value_or(std::array{0, 0, 0}) == std::array{0, 0, 0});
				++Levels;
			}
		}
	}
	CHECK(Levels >= 77 * 3);
}

TEST_CASE("A guest is drawn in colours of their own and heard", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		FGuestLevel Visit(Game, 0, 0, Invite(Hero));
		const TResult<FPlayArt> Art = LoadPlayArt(Folder, Visit.World.Value());
		REQUIRE(Art);
		const auto Picture = std::make_unique<FPlayPicture>(Visit.World.Value(), Art.Value());
		Picture->SetGuest(*Visit.State, Visit.Guest.get());
		Picture->Begin(*Visit.State);
		const auto Step = [&](int32 Keys)
		{
			Visit.Step(Keys);
			Picture->Step(*Visit.State, *Visit.Output);
		};
		for (int32 Count = 0; Count < 150; ++Count)
		{
			Step(0);
		}
		const FFrame& Frame = Picture->Latest();
		REQUIRE(Frame.WholeSets.size() == 1);
		const auto Theirs = std::ranges::find_if(Frame.Items, [](const FFrameItem& Item) { return Item.Ink.Colours == 1; });
		REQUIRE(Theirs != Frame.Items.end());
		// They stand where Jazz would.
		const FPlayer& Player = Visit.Player();
		const int32 Bottom = Theirs->Y + Theirs->OffsetY + Theirs->Source.Height;
		CHECK(std::abs(Bottom - (Player.Y + 32)) <= 4);
		CHECK(std::abs(Theirs->X - (Player.X + 16)) <= 1);

		// Long enough for the sounds to have faded in.
		std::vector<int16> Sound(IGameShell::SoundRate * 2);
		Visit.Guest->AddSound(Sound);
		CHECK(std::ranges::all_of(Sound, [](int16 Sample) { return Sample == 0; }));
		int32 Loudest = 0;
		for (int32 Count = 0; Count < 10; ++Count)
		{
			// Sounds of a few steps are over before long.
			std::vector<int16> SoundOfStep(IGameShell::SoundRate / 70 * 2);
			Step(PlayKey::Jump);
			Visit.Guest->AddSound(SoundOfStep);
			Loudest = std::max<int32>(Loudest, std::ranges::max(SoundOfStep));
		}
		CHECK(Loudest > 500);
	}
}

TEST_CASE("A wind that presses a guest against a wall does not hold them up", "[Jazz1][Jazz2][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	// The wind blows to the left here, where the wall is, over a floor.
	constexpr FPoint InWind{14 * 32, 11 * 32 - 12};
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : Tests::All)
	{
		CAPTURE(static_cast<int32>(Hero));
		Tests::FGuestLevel Level(Game, 3, 0, Tests::OpenAny(Hero));
		Level.StepAlone(0, 100);
		Level.PutAt(InWind);
		Level.StepAlone(0, 60);
		CHECK(Level.Player().bPushed);
		CHECK_FALSE(Level.Player().bCanFall);
		CHECK(Level.Player().Y > InWind.Y + 8);
	}
}
