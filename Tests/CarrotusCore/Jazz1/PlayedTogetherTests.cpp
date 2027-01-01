#include "Support/Jazz1Game.h"
#include "Support/PlayedKeys.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <cstdlib>
#include <memory>
#include <optional>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 TileSize = 32;

	namespace Kind
	{
		constexpr uint8 Enemy = 0;
		constexpr uint8 Item = 0x0b;
		constexpr uint8 Checkpoint = 0x0a;
		constexpr uint8 EndSign = 0x1b;
	}

	/** A level that several play. */
	struct FPartyLevel
	{
		FPartyLevel(const Tests::FJazz1Game& Game, int32 WorldNumber, int32 Number, int32 Players, EDifficulty Difficulty = EDifficulty::Easy)
			: World(LoadPlayWorld(Game.Folder, Game.Tables, WorldNumber, Number))
		{
			REQUIRE(World);
			StartGame(*State, Difficulty, Game.Tables.BlastAnimation, Players);
			StartLevel(World.Value(), *State);
		}

		void Step(int32 Count = 1, const FPlayInput& Input = {})
		{
			for (int32 Left = Count; Left > 0; --Left)
			{
				StepPlay(World.Value(), *State, Input, *Output);
			}
		}

		FOwnState& Of(int32 Index) { return State->Of(Index); }
		FPlayer& Player(int32 Index) { return State->Of(Index).Player; }

		/** The next tile of a kind, if there is one after that many. */
		std::optional<FPoint> Find(uint8 Wanted, int32 After = 0) const
		{
			for (int32 TileX = 0; TileX < LevelColumns; ++TileX)
			{
				for (int32 TileY = 0; TileY < LevelRows; ++TileY)
				{
					const uint16 Tile = State->Grid[static_cast<std::size_t>(TileX * LevelRows + TileY)];
					const std::size_t Number = (Tile & Tile::EventMask) >> 8;
					if (Number != 0 && Number < 0x7a && State->Events[Number].Kind == Wanted && State->Events[Number].Difficulty == 0 && --After < 0)
					{
						return FPoint{static_cast<int16>(TileX * TileSize), static_cast<int16>(TileY * TileSize)};
					}
				}
			}
			return std::nullopt;
		}

		/** By a warp, as the game itself puts a player elsewhere. */
		void Send(int32 Index, FPoint To)
		{
			FOwnState& Own = Of(Index);
			Own.WarpTo = To;
			Own.bWarps = true;
			Own.WarpWait = 1;
			Step();
		}

		void Kill(int32 Index)
		{
			Player(Index).Health = 0;
			Player(Index).bThrown = false;
			Player(Index).Dying = 1;
			Player(Index).DeathFrame = 100;
		}

		/** The first awake thing of a kind that is near a player. */
		FObject* Near(int32 Index, uint8 Wanted)
		{
			for (std::size_t Place = 0; Place < State->Objects.size(); ++Place)
			{
				FObject& Object = State->Objects[Place];
				if (State->ObjectUsed[Place] != 0 && Object.Kind == Wanted && std::abs(Object.X * PixelsPerColumn - Player(Index).X) < 96
					&& std::abs(Object.Y - Player(Index).Y) < 96)
				{
					return &Object;
				}
			}
			return nullptr;
		}

		TResult<FPlayWorld> World;
		std::unique_ptr<FPlayState> State = std::make_unique<FPlayState>();
		std::unique_ptr<FPlayOutput> Output = std::make_unique<FPlayOutput>();
	};
}

TEST_CASE("Everybody begins a level beside the others, on free ground", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	int32 Apart = 0;
	int32 Levels = 0;
	for (int32 World = 0; World <= 52; ++World)
	{
		for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
		{
			CAPTURE(World, Number);
			FPartyLevel Alone(Game, World, Number, 1);
			FPartyLevel Party(Game, World, Number, 4);
			CHECK(Party.Player(0).X == Alone.Player(0).X);
			CHECK(Party.Player(0).Y == Alone.Player(0).Y);
			for (int32 Index = 1; Index < 4; ++Index)
			{
				CAPTURE(Index);
				CHECK(std::abs(Party.Player(Index).X - Party.Player(0).X) <= 60);
				CHECK(Party.Player(Index).Lives == 3);
				CHECK(Party.Of(Index).Message.Text == EMessage::GetReady);
			}
			Apart += Party.Player(1).X != Party.Player(0).X || Party.Player(2).X != Party.Player(0).X ? 1 : 0;
			++Levels;
			Alone.Step(30);
			Party.Step(30);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				CAPTURE(Index);
				CHECK(std::abs(Party.Player(Index).Y - Alone.Player(0).Y) < 96);
			}
		}
	}
	CHECK(Apart > Levels * 3 / 4);
}

TEST_CASE("Each of those who play has keys, a view and a panel of their own", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPartyLevel Level(Game, 0, 0, 2);
	Level.Step(60);
	const int16 First = Level.Player(0).X;
	const int16 Second = Level.Player(1).X;
	const int16 View = Level.Of(0).Camera.X;
	Level.Step(60, {0, false, {PlayKey::Right}});
	CHECK(Level.Player(0).X == First);
	CHECK(Level.Player(1).X > Second + 60);
	CHECK(Level.State->Turn == 0);

	const std::optional<FPoint> Item = Level.Find(Kind::Item);
	REQUIRE(Item);
	Level.Send(1, *Item);
	Level.Step(2);
	CHECK(Level.Of(0).Camera.X == View);
	CHECK(Level.Of(1).Camera.X > View + 40);
	CHECK(Level.Player(1).Items >= 1);
	CHECK(Level.Player(0).Items == 0);
	CHECK(Level.Player(0).Score == 0);
	Level.Step(120);
	CHECK(Level.Of(1).Panel.Score > 0);
	CHECK(Level.Of(0).Panel.Score == 0);
}

TEST_CASE("A shot counts for whoever fired it", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPartyLevel Level(Game, 0, 0, 2);
	int32 Kills = 0;
	for (int32 After = 0; Kills < 3 && After < 40; ++After)
	{
		const std::optional<FPoint> Enemy = Level.Find(Kind::Enemy, After);
		if (!Enemy)
		{
			break;
		}
		Level.Send(1, {static_cast<int16>(Enemy->X - 2 * TileSize), Enemy->Y});
		Level.Player(1).SafeTime = 200;
		for (int32 Time = 0; Time < 60; ++Time)
		{
			Level.Player(1).bFacesRight = true;
			Level.Step(1, {0, false, {static_cast<uint16>(Time % 8 < 4 ? PlayKey::Fire : 0)}});
		}
		Kills = Level.Player(1).Kills;
	}
	CHECK(Kills >= 3);
	CHECK(Level.Player(0).Kills == 0);
	CHECK(Level.Player(1).Score > 0);
}

TEST_CASE("While somebody stands a level does not begin again for who loses a life", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPartyLevel Level(Game, 0, 0, 2);
	const std::optional<FPoint> Checkpoint = Level.Find(Kind::Checkpoint);
	const std::optional<FPoint> Item = Level.Find(Kind::Item);
	REQUIRE(Checkpoint);
	REQUIRE(Item);
	Level.Send(0, *Item);
	Level.Step(130);
	const int16 Items = Level.Player(0).Items;
	REQUIRE(Items >= 1);
	Level.Send(0, *Checkpoint);
	Level.Step(5);
	if (FObject* const Sign = Level.Near(0, Kind::Checkpoint); Sign != nullptr)
	{
		Sign->Health = 0;
		Level.Send(0, {static_cast<int16>(Sign->X * PixelsPerColumn), Sign->Y});
		Level.Step(5);
	}
	CHECK(std::abs(Level.Player(1).Checkpoint.X - Checkpoint->X) < 64);
	CHECK(Level.Player(1).Checkpoint.X == Level.Player(0).Checkpoint.X);

	const int16 Seconds = Level.State->SecondsLeft;
	Level.Player(1).Ammo[1] = 20;
	Level.Kill(1);
	Level.Step(2);
	CHECK(Level.Player(1).Lives == 2);
	CHECK(Level.Player(1).RespawnWait > 0);
	CHECK(Level.Of(1).Fade.To == EFadeTo::Black);
	CHECK(Level.Of(0).Fade.To != EFadeTo::Black);
	CHECK(Level.Player(1).Ammo[1] == 0);
	Level.Step(40);
	CHECK(Level.Player(1).RespawnWait == 0);
	CHECK(std::abs(Level.Player(1).X - Level.Player(1).Checkpoint.X) < 64);
	CHECK(Level.State->SecondsLeft <= Seconds);
	CHECK(Level.Player(0).Items == Items);
	CHECK(Level.Player(0).Lives == 3);

	// With nobody left standing it does.
	Level.Kill(0);
	Level.Kill(1);
	Level.Step(3);
	CHECK(Level.Player(0).Items == 0);
	CHECK(Level.State->SecondsLeft == Level.State->LevelSeconds);
	Level.Step(60);
	CHECK(Level.Player(0).Lives == 2);
	CHECK(Level.Player(1).Lives == 1);
}

TEST_CASE("Who has no life left watches the others until the next level", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPartyLevel Level(Game, 0, 0, 3);
	Level.Step(30);
	Level.Player(0).Lives = 0;
	Level.Player(0).Score = 4000;
	Level.Kill(0);
	Level.Step(2);
	CHECK(Level.Player(0).bOut);
	CHECK(Level.State->LeaveTime == 0);
	CHECK(Level.Of(0).Message.Text == EMessage::GameOver);
	Level.Step(60, {PlayKey::Left, false, {PlayKey::Right}});
	CHECK(Level.Of(0).Camera.X == Level.Of(1).Camera.X);
	CHECK(Level.Of(0).Camera.Y == Level.Of(1).Camera.Y);
	CHECK(Level.Of(0).Camera.X != Level.Of(2).Camera.X);
	CHECK(Level.Of(0).Message.Y > 0);

	// The second goes too, and the first looks on with the third.
	Level.Player(1).Lives = 0;
	Level.Kill(1);
	Level.Step(80);
	CHECK(Level.Of(0).Camera.X == Level.Of(2).Camera.X);
	CHECK(Level.Of(1).Camera.X == Level.Of(2).Camera.X);
	CHECK(Level.State->LeaveTime == 0);

	SECTION("The next level has all of them again")
	{
		StartLevel(Level.World.Value(), *Level.State);
		for (int32 Index = 0; Index < 3; ++Index)
		{
			CAPTURE(Index);
			CHECK_FALSE(Level.Player(Index).bOut);
			CHECK(Level.Player(Index).Lives == 3);
		}
		CHECK(Level.Player(0).Score == 4000);
	}
	SECTION("With the last of them the level is lost")
	{
		Level.Player(2).Lives = 0;
		Level.Kill(2);
		Level.Step(2);
		CHECK(Level.State->LeaveTime != 0);
		CHECK(Level.State->Exit == ELevelExit::Lost);
	}
}

TEST_CASE("What a level cannot be played without is there for everybody", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	// It begins with a board in the air, over nothing to stand on.
	FPartyLevel Level(Game, 17, 2, 4);
	Level.Step(60);
	for (int32 Index = 0; Index < 4; ++Index)
	{
		CAPTURE(Index);
		CHECK(Level.Player(Index).Flying == LastingEffect);
	}
	const uint32 Score = Level.Player(0).Score;
	Level.Step(30);
	CHECK(Level.Player(0).Score == Score);
}

TEST_CASE("Whoever finishes a level finishes it for all", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FPartyLevel Level(Game, 0, 0, 3);
	const std::optional<FPoint> End = Level.Find(Kind::EndSign);
	REQUIRE(End);
	Level.Step(30);
	Level.Player(0).Kills = 5;
	Level.Player(1).Kills = 7;
	Level.Player(2).bBonusStage = true;
	Level.Kill(2);
	Level.Send(1, {static_cast<int16>(End->X - 8), End->Y});
	Level.Step(2);
	FObject* const Sign = Level.Near(1, Kind::EndSign);
	REQUIRE(Sign != nullptr);
	Sign->Health = 0;
	Level.Player(1).X = static_cast<int16>(Sign->X * PixelsPerColumn);
	Level.Player(1).Column = Sign->X;
	Level.Player(1).Y = Sign->Y;
	Level.Step(2);
	REQUIRE(Level.State->End.Phase != EEndPhase::None);
	CHECK(Level.State->End.Finisher == 1);
	const int32 Enemies = Level.World.Value().Level.Enemies[0];
	CHECK(Level.State->End.EnemyPercent == std::min(12 * 100 / Enemies, 100));
	int32 Steps = 0;
	for (; !IsPlayOver(*Level.State) && Steps < 3000; ++Steps)
	{
		Level.Step();
	}
	CHECK(Steps < 3000);
	CHECK(Level.State->Exit == ELevelExit::BonusStage);
	for (int32 Index = 0; Index < 3; ++Index)
	{
		CAPTURE(Index);
		CHECK(std::abs(Level.Player(Index).X - Level.Player(1).X) < PictureWidth);
		CHECK(Level.Player(Index).Score >= 500);
		CHECK(Level.Of(Index).Fade.To == EFadeTo::Black);
	}
}

TEST_CASE("Four play every level at once, each their own way", "[Jazz1][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	int32 Most = 0;
	int32 Moved = 0;
	for (int32 World = 0; World <= 52; ++World)
	{
		for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
		{
			CAPTURE(World, Number);
			FPartyLevel Level(Game, World, Number, 4, EDifficulty::Hard);
			Level.World.Value().SetView(MostViewWidth / 2, PlayHeight * 2, true);
			constexpr int32 Length = 900;
			std::array<std::vector<uint16>, 4> Keys;
			std::array<int16, 4> Start{};
			for (std::size_t Index = 0; Index < Keys.size(); ++Index)
			{
				Keys[Index] = Tests::PlayedKeys(static_cast<uint32>(World * 10 + Number * 100 + static_cast<int32>(Index) * 7), Length);
				Start[Index] = Level.Player(static_cast<int32>(Index)).X;
			}
			bool bStaysInside = true;
			for (std::size_t Time = 0; Time < Length; ++Time)
			{
				Level.Step(1, {Keys[0][Time], false, {Keys[1][Time], Keys[2][Time], Keys[3][Time]}});
				Most = std::max(Most, Level.Output->PictureCount);
				for (int32 Index = 0; Index < 4; ++Index)
				{
					const FCamera& Camera = Level.Of(Index).Camera;
					bStaysInside = bStaysInside && Camera.X >= 0 && Camera.X <= LevelColumns * TileSize && Camera.Y >= 0 && Camera.Y <= LevelRows * TileSize;
				}
			}
			CHECK(bStaysInside);
			CHECK(Level.State->Turn == 0);
			for (std::size_t Index = 0; Index < Keys.size(); ++Index)
			{
				Moved += Level.Player(static_cast<int32>(Index)).X != Start[Index] ? 1 : 0;
			}
		}
	}
	CHECK(Most < FPlayOutput::MaxPictures);
	CHECK(Moved > 200);
}
