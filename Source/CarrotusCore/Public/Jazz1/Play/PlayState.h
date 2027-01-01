#pragma once

#include "Jazz1/Play/Hero.h"
#include "Jazz1/Play/OwnState.h"

namespace Carrotus::Jazz1
{
	enum class EDifficulty : uint8
	{
		Easy,
		Medium,
		Hard,
		Turbo,
	};

	enum class EEndPhase : uint8
	{
		None,
		/** The camera goes to the end sign. */
		Approach,
		Counting,
		Counted,
	};

	/** The sums at the end of a level. */
	struct FLevelEnd
	{
		EEndPhase Phase = EEndPhase::None;
		int16 CameraX = 0;
		int16 CameraY = 0;
		int16 Time = 0;
		int16 CountTime = 0;
		int16 TimeBonus = 0;
		int16 EnemyPercent = 0;
		int16 ItemPercent = 0;
		int16 PerfectBonus = 0;
		int16 ShownEnemies = 0;
		int16 ShownItems = 0;
		/** Whose view goes to the sign first. */
		int32 Finisher = 0;
	};

	/** How a level was left, by the numbers the run of levels goes by. */
	enum class ELevelExit : uint8
	{
		Lost = 0,
		Quit = 1,
		Finished = 2,
		Warped = 5,
		Skipped = 6,
		BonusStage = 9,
	};

	/**
	 * Everything that changes while a level is played: a value, so that a copy of it is a saved moment. What it has of a player
	 * belongs to the one whose turn it is, for whom a step does all it does; the others' waits until their turn comes.
	 */
	struct FPlayState : FOwnState
	{
		static constexpr int32 MostPlayers = FParty::Most;

		int32 PlayerCount = 1;
		/** The first one's between two steps. */
		int32 Turn = 0;
		std::array<FOwnState, MostPlayers> Others{};

		CARROTUSCORE_API void GiveTurn(int32 Index);
		FOwnState& Of(int32 Index) { return Index == Turn ? *this : Others[static_cast<std::size_t>(Index)]; }
		const FOwnState& Of(int32 Index) const { return Index == Turn ? *this : Others[static_cast<std::size_t>(Index)]; }

		EDifficulty Difficulty = EDifficulty::Medium;
		/** How many worlds the player has seen, this one with them. */
		int16 Worlds = 0;
		int16 LastWorld = -1;
		uint16 Step = 0;
		bool bOddStep = false;
		bool bFourthStep = false;
		uint32 RandomSeed = 0;
		/** Ticks of the clock since the program started. */
		uint16 Ticks = 0;
		int16 TimerCount = 0;
		int16 SecondsLeft = 0;
		int16 LevelSeconds = 0;

		/** The place in the recording that plays; none does below 0. */
		int32 DemoPlace = -1;

		/** The water stands around WaterRest, which follows WaterGoal; WaterY is where it is now. */
		int16 WaterY = 0;
		int16 WaterRest = 0;
		int16 WaterGoal = 0;
		int16 LevelWater = 0;

		/** The level's events as the difficulty made them; some of them remember what became of their objects. */
		std::array<FEvent, EventCount> Events{};
		std::array<uint16, LevelColumns * LevelRows> Grid{};
		/** Tiles whose object is awake: 1, or 2 where it will not come again. */
		std::array<uint8, LevelColumns * LevelRows> Awake{};
		/** Which picture each block shows, and the solid cells of the last sixteen, which breaking blocks borrow. */
		std::array<uint8, BlockCount> BlockPictures{};
		std::array<std::array<uint8, 8>, BreakingBlockCount> BreakingMasks{};
		std::array<uint8, BreakingBlockCount> BreakingUsed{};
		std::array<uint8, BreakingBlockCount> BreakingPictures{};

		/** How many objects the last step found awake; the more, the sooner they go to sleep. */
		int16 ObjectsAwake = 0;
		std::array<uint8, ObjectCount> ObjectUsed{};
		std::array<uint8, ObjectCount> ObjectFlash{};
		/** For so many steps more each stands still in the ice of the second game's weapon. */
		std::array<uint8, ObjectCount> ObjectFrozen{};
		std::array<FObject, ObjectCount> Objects{};
		std::array<FShot, ShotCount> Shots{};
		std::array<FEffect, EffectCount> Effects{};
		std::array<FPiece, PieceCount> Pieces{};
		std::array<FBridge, BridgeCount> Bridges{};
		FBoss Boss;

		FLevelEnd End;
		/** Counts from 1 once the level is being left; play is over at LeavesAt. */
		uint8 LeaveTime = 0;
		ELevelExit Exit = ELevelExit::Lost;
		uint8 NextLevel = 0;
		uint8 NextWorld = 0;
	};

	inline constexpr uint8 LeavesAt = 0x41;
}
