#include "Support/Jazz1Game.h"
#include "Support/PlayedKeys.h"

#include <algorithm>
#include <array>
#include <catch_amalgamated.hpp>
#include <memory>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** As much as the second game's camera shows on the widest and the tallest displays. */
	constexpr int32 WidthFromAfar = 1920;
	constexpr int32 HeightFromAfar = 600;

	struct FCrowd
	{
		std::ptrdiff_t Objects = 0;
		std::ptrdiff_t BreakingBlocks = 0;
		std::ptrdiff_t Bridges = 0;
	};

	/** The most of each that wakes when the level begins with the view here and there. */
	FCrowd LargestCrowd(FPlayWorld& World, FPlayState& State)
	{
		constexpr int32 TileColumns = 8;
		constexpr int32 TileSize = 32;
		FCrowd Most;
		for (int32 TileX = 5; TileX < LevelColumns - 5; TileX += 7)
		{
			for (int32 TileY = 2; TileY < LevelRows - 2; TileY += 4)
			{
				World.Level.StartColumn = static_cast<int16>(TileX * TileColumns);
				World.Level.StartY = static_cast<int16>(TileY * TileSize);
				StartGame(State, EDifficulty::Hard, World.Tables.BlastAnimation);
				StartLevel(World, State);
				Most.Objects = std::max(Most.Objects, std::count(State.ObjectUsed.begin(), State.ObjectUsed.end(), uint8{1}));
				Most.BreakingBlocks = std::max(Most.BreakingBlocks, std::count(State.BreakingUsed.begin(), State.BreakingUsed.end(), uint8{1}));
				Most.Bridges = std::max(
					Most.Bridges, std::count_if(State.Bridges.begin(), State.Bridges.end(), [](const FBridge& Bridge) { return Bridge.bUsed; }));
			}
		}
		return Most;
	}

	/** Whether the thing of a tile is to be awake whenever it is in sight: neither scenery nor one of the few that come and go by themselves. */
	bool StaysAwake(const FPlayState& State, std::size_t Place)
	{
		constexpr std::array<uint8, 7> Others{0x10, 0x15, 0x19, 0x25, 0x26, 0x28, 0x2d};
		constexpr std::size_t LastWaking = 0x79;
		const std::size_t Number = (State.Grid[Place] & Tile::EventMask) >> 8;
		// These are there on hard, which the flights are played on.
		constexpr uint8 MostOnHard = 2;
		return Number != 0 && Number <= LastWaking && State.Events[Number].Difficulty <= MostOnHard
			&& std::ranges::find(Others, State.Events[Number].Behaviour) == Others.end();
	}

	struct FFlight
	{
		int32 Steps = 0;
		int32 MostAwake = 0;
		int32 AsleepInSight = 0;
	};

	/** The player is carried to and fro through a level, a few rows lower or higher each time, for as long as nothing takes them elsewhere. */
	FFlight FlyThrough(const FPlayWorld& World, FPlayState& State, int32 PlayerCount, int32 TileX, int32 TileY, int32 RowsEachTime)
	{
		constexpr int32 TileSize = 32;
		constexpr int32 Speed = 6;
		constexpr int32 Most = 20000;
		const auto Output = std::make_unique<FPlayOutput>();
		StartGame(State, EDifficulty::Hard, World.Tables.BlastAnimation, PlayerCount);
		StartLevel(World, State);
		FFlight Flight;
		int32 X = TileX * TileSize;
		int32 Y = TileY * TileSize;
		int32 GoalY = Y;
		int32 Way = Speed;
		for (; Flight.Steps < Most; ++Flight.Steps)
		{
			FPlayer& Player = State.Player;
			if (Y != GoalY)
			{
				Y += std::clamp(GoalY - Y, -Speed, Speed);
			}
			else if (X += Way; X < TileSize || X > LevelColumns * TileSize - 6 * TileSize)
			{
				Way = -Way;
				GoalY += RowsEachTime * TileSize;
			}
			Player.X = static_cast<int16>(X);
			Player.Y = static_cast<int16>(Y);
			Player.SpeedX = 0;
			Player.SpeedY = 0;
			Player.Health = 8;
			Player.BlinkTime = 100;
			StepPlay(World, State, {0}, *Output);
			if (GoalY < 0 || Player.RespawnWait != 0 || Player.Dying != 0 || State.WarpWait != 0 || State.LeaveTime != 0 || State.End.Phase != EEndPhase::None)
			{
				break;
			}
			Flight.MostAwake = std::max<int32>(Flight.MostAwake, State.ObjectsAwake);
			// The tiles that are in sight as a whole.
			const int32 Left = std::clamp(State.Camera.X - (World.AwakeWidth - PictureWidth) / 2, 0, LevelColumns * TileSize - World.AwakeWidth) / TileSize + 1;
			const int32 Top = std::clamp(State.Camera.Y - (World.AwakeHeight - PlayHeight) / 2, 0, LevelRows * TileSize - World.AwakeHeight) / TileSize + 1;
			for (int32 Column = Left; Column < Left + World.AwakeWidth / TileSize - 1; ++Column)
			{
				for (int32 Row = Top; Row < std::min(Top + World.AwakeHeight / TileSize - 1, LevelRows); ++Row)
				{
					const auto Place = static_cast<std::size_t>(Column * LevelRows + Row);
					Flight.AsleepInSight += State.Awake[Place] == 0 && StaysAwake(State, Place) ? 1 : 0;
				}
			}
		}
		return Flight;
	}
}

TEST_CASE("The largest views have room for all that is in sight, wherever they stand", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto State = std::make_unique<FPlayState>();
	int32 Levels = 0;
	for (int32 World = 0; World <= 52; ++World)
	{
		for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
		{
			CAPTURE(World, Number);
			TResult<FPlayWorld> Loaded = LoadPlayWorld(Folder, Game.Tables, World, Number);
			REQUIRE(Loaded);
			for (const bool bFar : {false, true})
			{
				CAPTURE(bFar);
				Loaded.Value().SetView(bFar ? WidthFromAfar : MostViewWidth, bFar ? HeightFromAfar : PlayHeight, true);
				const FCrowd Most = LargestCrowd(Loaded.Value(), *State);
				// What the view left behind lately is awake too, and enemies bring others.
				CHECK(Most.Objects <= ObjectCount * 4 / 5);
				CHECK((bFar || Most.BreakingBlocks < BreakingBlockCount));
				CHECK(Most.Bridges < BridgeCount);
			}
			++Levels;
		}
	}
	CHECK(Levels >= 77);
}

TEST_CASE("Whatever a larger view comes back to is awake, however many things are", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto State = std::make_unique<FPlayState>();
	struct FCase
	{
		int32 World;
		int32 Number;
		int32 TileX;
		int32 TileY;
		int32 Rows;
		int32 LeastSteps;
	};
	// In Medivo a sword was seen from below, and gone for whoever came around to it from the right.
	for (const FCase& Case : {FCase{2, 0, 17, 14, -5, 3500}, FCase{4, 0, 3, 5, 5, 10000}, FCase{5, 0, 3, 5, 5, 10000}, FCase{15, 0, 3, 5, 5, 10000}})
	{
		TResult<FPlayWorld> World = LoadPlayWorld(Folder, Game.Tables, Case.World, Case.Number);
		REQUIRE(World);
		for (const auto& [Width, Height, Players] : {std::array{854, 390, 1}, std::array{MostViewWidth, PlayHeight, 1}, std::array{WidthFromAfar, HeightFromAfar, 1}, std::array{640, 260, 2}})
		{
			CAPTURE(Case.World, Case.Number, Width, Height, Players);
			World.Value().SetView(Width, Height, true);
			const FFlight Flight = FlyThrough(World.Value(), *State, Players, Case.TileX, Case.TileY, Case.Rows);
			CHECK(Flight.Steps >= Case.LeastSteps);
			CHECK(Flight.MostAwake > 30);
			CHECK(Flight.MostAwake < ObjectCount);
			CHECK(Flight.AsleepInSight == 0);
		}
	}
}

TEST_CASE("However many blocks that break are in sight, those around the player can be broken", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto State = std::make_unique<FPlayState>();
	const auto Output = std::make_unique<FPlayOutput>();
	constexpr int32 TileSize = 32;
	constexpr uint8 BreakingBlock = 0x15;
	TResult<FPlayWorld> World = LoadPlayWorld(Folder, Game.Tables, 7, 0);
	REQUIRE(World);
	World.Value().SetView(WidthFromAfar, HeightFromAfar, true);
	int32 Asleep = 0;
	int32 Around = 0;
	const auto LookAround = [&] {
		for (int32 TileX = State->Player.X / TileSize - 4; TileX <= State->Player.X / TileSize + 4; ++TileX)
		{
			for (int32 TileY = State->Player.Y / TileSize - 2; TileY <= State->Player.Y / TileSize + 2; ++TileY)
			{
				if (TileX < 0 || TileX >= LevelColumns || TileY < 0 || TileY >= LevelRows)
				{
					continue;
				}
				const std::size_t Place = static_cast<std::size_t>(TileX * LevelRows + TileY);
				const std::size_t Number = (State->Grid[Place] & Tile::EventMask) >> 8;
				if (Number != 0 && Number < State->Events.size() && State->Events[Number].Behaviour == BreakingBlock
					&& State->Events[Number].Difficulty == 0)
				{
					++Around;
					Asleep += State->Awake[Place] == 0 ? 1 : 0;
				}
			}
		}
	};
	std::ptrdiff_t Most = 0;
	for (int32 TileX = 5; TileX < LevelColumns - 5; TileX += 5)
	{
		for (int32 TileY = 2; TileY < LevelRows - 2; TileY += 3)
		{
			World.Value().Level.StartColumn = static_cast<int16>(TileX * 8);
			World.Value().Level.StartY = static_cast<int16>(TileY * TileSize);
			StartGame(*State, EDifficulty::Hard, World.Value().Tables.BlastAnimation);
			StartLevel(World.Value(), *State);
			LookAround();
			Most = std::max(Most, std::ranges::count(State->BreakingUsed, uint8{1}));
			for (const uint16 Keys : Tests::PlayedKeys(static_cast<uint32>(TileX * LevelRows + TileY), 60))
			{
				StepPlay(World.Value(), *State, {Keys}, *Output);
			}
			LookAround();
		}
	}
	CHECK(Most == BreakingBlockCount);
	CHECK(Around > 100);
	CHECK(Asleep == 0);
}

TEST_CASE("A level is loaded with the original's view", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const TResult<FPlayWorld> World = LoadPlayWorld(Folder, Game.Tables, 0, 0);
	REQUIRE(World);
	CHECK(World.Value().ViewWidth == PictureWidth);
	CHECK(World.Value().ViewHeight == PlayHeight);
	CHECK(World.Value().AwakeWidth == PictureWidth);
	CHECK(World.Value().AwakeHeight == PlayHeight);
	CHECK(World.Value().Demo.empty());
}

TEST_CASE("With only the original's part of a larger view awake, play goes as in the original", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto Play = [&](int32 Width, int32 Height, bool bAllAwake) {
		TResult<FPlayWorld> World = LoadPlayWorld(Folder, Game.Tables, 0, 0);
		REQUIRE(World);
		auto State = std::make_unique<FPlayState>();
		const auto Output = std::make_unique<FPlayOutput>();
		StartGame(*State, EDifficulty::Hard, Game.Tables.BlastAnimation);
		StartLevel(World.Value(), *State);
		ChangeView(World.Value(), *State, Width, Height, bAllAwake);
		for (const uint16 Keys : Tests::PlayedKeys(11, 1500))
		{
			StepPlay(World.Value(), *State, {Keys}, *Output);
		}
		return State;
	};
	const auto Same = [](const FPlayState& A, const FPlayState& B) {
		return A.RandomSeed == B.RandomSeed && A.ObjectUsed == B.ObjectUsed && A.Player.X == B.Player.X && A.Player.Y == B.Player.Y
			&& A.Player.Score == B.Player.Score;
	};
	const std::unique_ptr<FPlayState> Original = Play(PictureWidth, PlayHeight, true);
	CHECK(Same(*Play(MostViewWidth, PlayHeight, false), *Original));
	CHECK_FALSE(Same(*Play(MostViewWidth, PlayHeight, true), *Original));
	CHECK(Same(*Play(MostFarWidth, MostFarHeight, false), *Original));
	CHECK_FALSE(Same(*Play(PictureWidth, MostFarHeight, true), *Original));
}
