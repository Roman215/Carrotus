#pragma once

#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	namespace BossState
	{
		/** Beaten; the level ends soon. */
		inline constexpr uint8 IsOver = 0x11;
		/** A player has come near, and it is about to appear. */
		inline constexpr uint8 Comes = 0x21;
	}

	/** Whether a player has come to where the boss's song begins. */
	bool IsBossCalled(const FStepContext& C);
	/** One of the level's texts is told to every player. */
	void TellAll(FStepContext& C, int32 Text, int32 Time);
	inline constexpr int32 LastWordsTime = 420;
	/** What an event says from its bit Shift on, in four bits: with most bosses the number of a text. */
	int32 HomeParameter(const FStepContext& C, const FObject& O, int32 Shift, int32 Bits = 4);

	/** The panel shows a boss's strength while it is there, and lets it run out when it is beaten. */
	void ShowStrength(FStepContext& C, int32 Index);
	void EndStrength(FStepContext& C);
	/** One or the other, by the boss's state. */
	void TellStrength(FStepContext& C, int32 Index);

	/** Every player's view goes to an object; its way back is up to the boss. */
	void LookAtBoss(FStepContext& C, const FObject& O);

	/** The time after a boss is beaten, in steps: its last words can be read, then the level ends, sooner when somebody fires. */
	namespace BossEnd
	{
		inline constexpr int32 CanBeCutFrom = 0x119;
		inline constexpr int32 CanBeCutSoon = 0x47;
		inline constexpr int32 AfterCut = 0x1c7;
		inline constexpr int32 LevelEnds = 0x1ea;
	}
	bool IsCutShort(const FStepContext& C, int32 Time, int32 From);
	void EndLevelAfter(FStepContext& C, int32 Time, ELevelEnd End = ELevelEnd::Finished);
	void StepBossEnd(FStepContext& C, FObject& O, int32 CutFrom = BossEnd::CanBeCutFrom, ELevelEnd End = ELevelEnd::Finished);
	/** The same with the last words the boss's event names. */
	void StepLastWords(FStepContext& C, FObject& O, int32 CutFrom = BossEnd::CanBeCutFrom);

	/** Whether the spot its picture stands on is in the ground. */
	inline bool IsInGround(FStepContext& C, const FObject& O)
	{
		const FLoadedFrame& Frame = C.FrameOf(O);
		return C.TestPoint(O.X + (Frame.Width / 2 + Frame.Hot.X) * Pixel, O.Y + (Frame.Hot.Y - Frame.Cold.Y) * Pixel) != 0;
	}
	/** A boss that has landed looks back when it is too far from where it lives, or from the player. */
	inline void LookBack(FObject& O, int32 PlayerX)
	{
		constexpr int32 FarFromHome = 128 * Pixel;
		constexpr int32 PastPlayer = 32 * Pixel;
		if (O.Direction >= 1 && (O.X > O.HomeX + FarFromHome || O.X > PlayerX + PastPlayer))
		{
			O.Direction = -1;
		}
		else if (O.Direction < 0 && (O.X < O.HomeX - FarFromHome || O.X < PlayerX - PastPlayer))
		{
			O.Direction = 1;
		}
	}
	/** Goes on to the next picture and stays at the last; true when it is there. */
	inline bool AnimateToEnd(const FStepContext& C, FObject& O)
	{
		const int32 Count = C.FrameCount(O.Animation);
		if (++O.AnimationStep < Count)
		{
			return false;
		}
		O.AnimationStep = static_cast<int8>(Count - 1);
		return true;
	}

	/** Now and then something goes off on one that is about to fall apart. */
	void BurnHereAndThere(FStepContext& C, const FObject& O);
}
