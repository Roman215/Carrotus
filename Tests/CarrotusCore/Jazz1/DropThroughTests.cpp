#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 Drops = PlayKey::Down | PlayKey::Jump;

	struct FWho
	{
		EHero Hero;
		EPlayStyle Style;
		/** The first game's own Jazz needs nobody to stand in for him. */
		bool bGuest = true;

		std::shared_ptr<IGuest> Open() const { return bGuest ? Tests::OpenAny(Hero, Style) : nullptr; }
	};

	std::vector<FWho> Everybody()
	{
		std::vector<FWho> Found{{EHero::Jazz, EPlayStyle::FirstGame, false}};
		for (const EHero Hero : Tests::All)
		{
			Found.push_back({Hero, EPlayStyle::FirstGame});
			Found.push_back({Hero, EPlayStyle::SecondGame});
		}
		return Found;
	}

	/** A level in which only what carries is awake. */
	struct FDropLevel : Tests::FGuestLevel
	{
		FDropLevel(const Tests::FJazz1Game& Game, int32 WorldNumber, int32 Number, std::shared_ptr<IGuest> InGuest, bool bDrops = true)
			: FGuestLevel(Game, WorldNumber, Number, std::move(InGuest))
		{
			World.Value().bDropsThrough = bDrops;
			Play(0, 100);
		}

		void Play(int32 Keys, int32 Count = 1)
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				for (std::size_t Index = 0; Index < ObjectCount; ++Index)
				{
					State->ObjectUsed[Index] = State->Objects[Index].Kind == Platform || State->Objects[Index].Behaviour == Bridge ? State->ObjectUsed[Index] : uint8{0};
				}
				Step(Keys);
			}
		}

		/** Is held in the air above a place until all there is awake, and then let go; beside it where something would sink for that long. */
		void StandAt(FPoint Place, bool bCarried = false, int32 Up = 40)
		{
			const FPoint Above{static_cast<int16>(Place.X - (bCarried ? 64 : 0)), static_cast<int16>(Place.Y - Up)};
			for (int32 Count = 0; Count < 60; ++Count)
			{
				PutAt(Above);
				State->Player.SpeedY = 0;
				Play(0);
			}
			PutAt({Place.X, Above.Y});
			for (int32 Count = 0; Count < 200 && !IsCarried(); ++Count)
			{
				// Platforms go about, and are met where they are.
				for (std::size_t Index = 0; bCarried && Index < ObjectCount; ++Index)
				{
					const FObject& Object = State->Objects[Index];
					if (State->ObjectUsed[Index] != 0 && Object.Kind == Platform && Object.Behaviour != Bridge && std::abs(Object.X * PixelsPerColumn - Place.X) < 160 && std::abs(Object.Y - Place.Y) < 160)
					{
						PutAt({static_cast<int16>(Object.X * PixelsPerColumn), static_cast<int16>(Object.Y - 0x1c)});
						State->Player.SpeedY = 0;
					}
				}
				Play(0);
			}
			REQUIRE(IsCarried() == bCarried);
			REQUIRE(Player().Dying == 0);
		}

		bool IsCarried() const { return Player().bOnPlatform || Player().bOnBridge; }

		uint16& TileAt(int32 X, int32 Y) { return State->Grid[static_cast<std::size_t>(X * LevelRows + Y)]; }

		static constexpr uint8 Platform = 6;
		static constexpr uint8 Bridge = 0x1c;
	};

	struct FFloor
	{
		int32 World;
		int32 Number;
		FPoint Place;
		bool bCarried;
	};
	constexpr FPoint Thin{20 * 32, 129};
	/** A thin floor, a hanging bridge, a platform that goes to and fro, and one that sinks. */
	constexpr FFloor Floors[] = {{0, 1, Thin, false}, {17, 0, {1080, 905}, true}, {2, 0, {43 * 32, 1870}, true}, {9, 1, {6 * 32, 1939}, true}};

	/** Open air of the second level in which floors can be built, and one of its own. */
	constexpr int32 AirX = 137;
	constexpr int32 AirY = 20;
	void BuildFloor(FDropLevel& Level, int32 TileY)
	{
		const uint16 Own = Level.TileAt(20, 5);
		for (int32 X = AirX; X < AirX + 4; ++X)
		{
			Level.TileAt(X, TileY) = Own;
		}
	}
	constexpr FPoint On(int32 TileY) { return {(AirX + 1) * 32, static_cast<int16>(TileY * 32 - 0x1f)}; }
}

TEST_CASE("Down and jump lead back through what one jumps up through", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 BodyHeight = 0x20;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		for (const FFloor& Floor : Floors)
		{
			CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest, Floor.World, Floor.Number);
			FDropLevel Level(Game, Floor.World, Floor.Number, Who.Open());
			Level.StandAt(Floor.Place, Floor.bCarried);
			Level.Play(PlayKey::Down, 6);
			const int32 Stood = Level.Player().Y;
			int32 Highest = Stood;
			int32 Lowest = Stood;
			// There are spikes below one of them, which throw who comes down back up.
			for (int32 Step = 0; Step < 40 && Lowest <= Stood + BodyHeight; ++Step)
			{
				Level.Play(Drops);
				Highest = std::min<int32>(Highest, Level.Player().Y);
				Lowest = std::max<int32>(Lowest, Level.Player().Y);
			}
			CHECK(Lowest > Stood + BodyHeight);
			CHECK(Highest >= Stood - 2);
			CHECK(Level.Player().Dying == 0);
			Level.Play(0, 20);
			CHECK(Level.Player().DropTime == 0);

			FDropLevel Usual(Game, Floor.World, Floor.Number, Who.Open(), false);
			Usual.StandAt(Floor.Place, Floor.bCarried);
			Usual.Play(PlayKey::Down, 6);
			Usual.Play(Drops);
			CHECK((Usual.Player().SpeedY < 0 || Usual.Player().Y <= Stood + 2));
			CHECK(Usual.Player().DropTime == 0);
		}
	}
}

TEST_CASE("Where nothing below lets anybody through it is a jump as ever", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		// Solid ground, and a floor right above it with no room between them.
		for (const bool bFloor : {false, true})
		{
			CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest, bFloor);
			FDropLevel With(Game, 0, 1, Who.Open());
			FDropLevel Without(Game, 0, 1, Who.Open(), false);
			int32 Different = 0;
			for (FDropLevel* Level : {&With, &Without})
			{
				Level->StandAt(Tests::Flat);
				const int32 Below = (Level->Player().Y + 0x1f) / 32;
				for (int32 X = Tests::Flat.X / 32 - 2; bFloor && X < Tests::Flat.X / 32 + 3; ++X)
				{
					uint16& Tile = Level->TileAt(X, Below);
					Tile = static_cast<uint16>((Tile & Tile::BlockMask) | 0x7a << 8);
				}
			}
			const int32 Stood = With.Player().Y;
			int32 Highest = Stood;
			for (int32 Step = 0; Step < 120; ++Step)
			{
				const int32 Keys = Step < 6 ? PlayKey::Down : Step < 40 ? Drops : 0;
				With.Play(Keys);
				Without.Play(Keys);
				Different += With.Player().X != Without.Player().X || With.Player().Y != Without.Player().Y || With.Player().Animation != Without.Player().Animation ? 1 : 0;
				Highest = std::min<int32>(Highest, With.Player().Y);
			}
			CHECK(Different == 0);
			// Some have a move of their own on these keys, which leads nowhere up.
			CHECK((Highest < Stood - 20 || (Who.Style == EPlayStyle::SecondGame && Who.Hero != EHero::Jazz)));
		}
	}
}

TEST_CASE("One press leads through one floor", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest);
		FDropLevel Level(Game, 0, 1, Who.Open());
		BuildFloor(Level, AirY);
		BuildFloor(Level, AirY + 3);
		// These two are too near each other for anybody to stand between them.
		BuildFloor(Level, AirY + 6);
		BuildFloor(Level, AirY + 7);
		Level.StandAt(On(AirY));
		const int32 First = Level.Player().Y;
		REQUIRE(std::abs(First - On(AirY).Y) <= 2);
		Level.Play(PlayKey::Down, 6);
		Level.Play(Drops, 100);
		CHECK(std::abs(Level.Player().Y - First - 3 * 32) <= 2);
		Level.Play(PlayKey::Down, 3);
		Level.Play(Drops, 100);
		CHECK(std::abs(Level.Player().Y - First - 6 * 32) <= 2);
		Level.Play(PlayKey::Down, 3);
		Level.Play(Drops, 3);
		Level.Play(0, 200);
		CHECK(Level.Player().Y > First + 8 * 32);
		CHECK(Level.Player().Dying == 0);
		CHECK_FALSE(Level.Player().bCanFall);
	}
}

TEST_CASE("Solid ground under one foot, or a low floor at the ears, holds nobody back", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	// The broader guests have a foot on the end of solid ground here. There is a ceiling right above.
	constexpr FPoint Seam{724, 962};
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest);
		FDropLevel Level(Game, 0, 1, Who.Open());
		Level.StandAt(Seam, false, 2);
		Level.Play(PlayKey::Down, 6);
		Level.Play(Drops, 30);
		CHECK(Level.Player().Y > Seam.Y + 40);

		// The lower one is so near the ground that a floor is at the ears of who stands there.
		FDropLevel Low(Game, 0, 1, Who.Open());
		Low.StandAt(Tests::Flat);
		const int32 Ground = Low.Player().Y;
		const uint16 Own = Low.TileAt(20, 5);
		for (int32 X = Tests::Flat.X / 32 - 2; X < Tests::Flat.X / 32 + 3; ++X)
		{
			Low.TileAt(X, (Ground + 0x1f) / 32 - 1) = Own;
		}
		Low.StandAt({Tests::Flat.X, static_cast<int16>(Ground - 32)});
		REQUIRE(std::abs(Low.Player().Y - Ground + 32) <= 2);
		Low.Play(PlayKey::Down, 6);
		Low.Play(Drops, 40);
		CHECK(Low.Player().DropTime == 0);
	}
}

TEST_CASE("Everybody gets to the turtles under the treetops of the second level, and out again", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	// Seven sloped tops in a row over a pit without another way in: only who has feet as narrow as Jazz's slips between them, at some places.
	constexpr int32 FirstTop = 42;
	constexpr int32 LastTop = 48;
	constexpr int32 TopsY = 24;
	constexpr int32 TurtlesY = 26;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		for (int32 Top = FirstTop; Top < LastTop; ++Top)
		{
			CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest, Top);
			Tests::FGuestLevel Level(Game, 0, 1, Who.Open(), EDifficulty::Turbo);
			Level.World.Value().bDropsThrough = true;
			const auto Turtles = [&]
			{
				return std::ranges::count_if(std::array{FirstTop, LastTop}, [&](int32 X) { return (Level.State->Grid[static_cast<std::size_t>(X * LevelRows + TurtlesY)] & Tile::EventMask) != 0; });
			};
			const auto IsBelow = [&] { return Level.Player().Y > (TopsY + 1) * 32; };
			// Who has just been hurt is left alone by what goes about there.
			const auto StepSafely = [&](int32 Keys, int32 Count = 1)
			{
				for (int32 Left = Count; Left > 0; --Left)
				{
					Level.State->Player.SafeTime = 100;
					Level.State->Player.BlinkTime = 101;
					Level.Step(Keys);
				}
			};
			for (int32 Count = 0; Count < 60; ++Count)
			{
				Level.PutAt({static_cast<int16>(Top * 32), TopsY * 32 - 36});
				Level.State->Player.SpeedY = 0;
				StepSafely(0);
			}
			StepSafely(0, 40);
			REQUIRE_FALSE(IsBelow());
			REQUIRE(Turtles() == 2);
			StepSafely(PlayKey::Down, 6);
			StepSafely(Drops, 30);
			CHECK(IsBelow());
			for (int32 Step = 0; Step < 900 && Turtles() != 0; ++Step)
			{
				StepSafely((Step / 150 % 2 == 0 ? PlayKey::Left : PlayKey::Right) | (Step % 8 < 4 ? PlayKey::Fire : 0));
			}
			CHECK(Turtles() == 0);
			CHECK(Level.Player().Dying == 0);
			CHECK(IsBelow());
			// The ground goes on over both ends.
			Level.PutAt({static_cast<int16>((FirstTop + LastTop) / 2 * 32), (TurtlesY + 1) * 32 - 40});
			Level.StepAlone(0, 40);
			for (int32 Step = 0; Step < 200 && (IsBelow() || Level.Player().bCanFall); ++Step)
			{
				Level.StepAlone(PlayKey::Jump);
			}
			CHECK_FALSE(IsBelow());
		}
	}
}

TEST_CASE("Nobody jumps by the keys that lead down while they walk over slopes", "[Jazz1][Jazz2][Guests][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr FPoint OverTops{45 * 32, 24 * 32 - 36};
	constexpr int32 Below = 25 * 32;
	/** Where these keys do not lead on to the solid ground beside the tops. */
	constexpr int32 FarLeft = 43 * 32 + 16;
	constexpr int32 FarRight = 47 * 32;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FWho& Who : Everybody())
	{
		for (const int32 Way : {PlayKey::Left, PlayKey::Right})
		{
			for (int32 Steps = 1; Steps < 40; ++Steps)
			{
				CAPTURE(static_cast<int32>(Who.Hero), static_cast<int32>(Who.Style), Who.bGuest, Way, Steps);
				FDropLevel Level(Game, 0, 1, Who.Open());
				Level.StandAt(OverTops, false, 0);
				Level.Play(Way, Steps);
				// Whose feet are as narrow as Jazz's falls between them at times.
				if (Level.Player().Y > OverTops.Y + 40 || Level.Player().X < FarLeft || Level.Player().X > FarRight)
				{
					continue;
				}
				const int32 Stood = Level.Player().Y;
				int32 Highest = Stood;
				for (int32 Step = 0; Step < 40; ++Step)
				{
					Level.Play(Step < 3 ? Way | PlayKey::Down : Way | Drops);
					Highest = std::min<int32>(Highest, Level.Player().Y);
				}
				CHECK(Highest >= Stood - 24);
				CHECK(Level.Player().Y > Below);
			}
		}
	}
}

TEST_CASE("Who holds the key since they jumped goes on hopping", "[Jazz1][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FDropLevel With(Game, 0, 1, nullptr);
	FDropLevel Without(Game, 0, 1, nullptr, false);
	int32 Different = 0;
	int32 Hops = 0;
	for (FDropLevel* Level : {&With, &Without})
	{
		BuildFloor(*Level, AirY);
		Level->StandAt(On(AirY));
	}
	for (int32 Step = 0; Step < 300; ++Step)
	{
		const int32 Keys = PlayKey::Jump | (Step > 10 ? PlayKey::Down : 0);
		const bool bRose = With.Player().SpeedY < 0;
		With.Play(Keys);
		Without.Play(Keys);
		Hops += !bRose && With.Player().SpeedY < 0 ? 1 : 0;
		Different += With.Player().Y != Without.Player().Y ? 1 : 0;
	}
	CHECK(Different == 0);
	CHECK(Hops > 2);
}

TEST_CASE("One player drops off a bridge that goes on carrying another", "[Jazz1][DropThrough]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const FFloor& Bridge = Floors[1];
	FDropLevel Level(Game, Bridge.World, Bridge.Number, nullptr);
	Level.StandAt(Bridge.Place, true);
	FPlayState& State = *Level.State;
	State.PlayerCount = 2;
	State.Others[1] = static_cast<const FOwnState&>(State);
	const auto Step = [&](int32 Keys)
	{
		FPlayInput Input{static_cast<uint32>(Keys), false};
		StepPlay(Level.World.Value(), State, Input, *Level.Output, std::span<IGuest* const>{});
	};
	for (int32 Count = 0; Count < 10; ++Count)
	{
		Step(PlayKey::Down);
	}
	REQUIRE(State.Of(0).Player.bOnBridge);
	REQUIRE(State.Of(1).Player.bOnBridge);
	const int32 Stood = State.Of(1).Player.Y;
	for (int32 Count = 0; Count < 25; ++Count)
	{
		Step(Drops);
	}
	CHECK(State.Of(0).Player.Y > Stood + 60);
	CHECK(State.Of(1).Player.bOnBridge);
	CHECK(std::abs(State.Of(1).Player.Y - Stood) <= 4);
}
