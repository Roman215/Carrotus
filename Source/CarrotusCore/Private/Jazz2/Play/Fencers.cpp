#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		constexpr int32 FencerLeaps = 0;
		constexpr int32 FencerStands = 1;

		void LeapAsFencer(FStepContext& C, FObject& O, int32 Up, int32 SpeedY, int32 SpeedX)
		{
			constexpr int32 LeapSound = 0xb1;
			constexpr int32 LeapVolume = 0x34;
			O.State = Leaps;
			O.Counter = 0;
			ChangeTo(C, O, AnimationSet::Fencer, FencerLeaps);
			O.Y -= Up;
			O.SpeedY = SpeedY;
			O.SpeedX = SpeedX;
			C.PlaySoundAt(O, LeapSound, LeapVolume);
		}

		/** It leaps at who shoots, and back from who only comes near. */
		void WatchPlayers(FStepContext& C, int32 Index)
		{
			constexpr int32 SeesWithin = 0x20000;
			constexpr int32 AttacksWithin = 0x10000;
			constexpr int32 ShrinksWithin = 0x6400;
			constexpr int32 JustFired = 0x14;
			constexpr int32 ShrinksAfter = 0x8c;
			FObject& O = C.Object(Index);
			const FNearest Nearest = FindPlayer(C, Index, SeesWithin);
			if (Nearest.Index < 0)
			{
				return;
			}
			const FPlayer& P = C.Player(Nearest.Index);
			LookAt(O, P.X);
			if (!IsLevelWith(O, P.Y))
			{
				return;
			}
			if (Nearest.Distance < AttacksWithin && P.SinceFire < JustFired)
			{
				LeapAsFencer(C, O, 6 * Pixel, -5 * Pixel, O.Direction * 2 * Pixel);
			}
			else if (Nearest.Distance < ShrinksWithin && C.World.Difficulty >= 1 && O.Counter > ShrinksAfter)
			{
				LeapAsFencer(C, O, 4 * Pixel, -2 * Pixel, O.Direction * -Pixel);
			}
		}
	}

	void StepFencer(FStepContext& C, int32 Index)
	{
		constexpr std::array<int32, 4> SwordSounds{0x64, 0x65, 0x66, 0x67};
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = Waits;
			return;
		case Leaps:
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			if (C.TestPoint(O.X, O.Y + FeetOf(C, O)) == 0)
			{
				FallHard(C, O);
			}
			else
			{
				O.SpeedX = 0;
				O.SpeedY = 0;
				O.State = Waits;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Fencer, FencerStands);
			}
			if (AnimateAfter(C, O, 4))
			{
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
			}
			break;
		case Waits:
			WatchPlayers(C, Index);
			if ((++O.Counter & 3) == 3)
			{
				C.Animate(O);
				if (O.AnimationStep == 10)
				{
					C.PlaySoundAt(O, OneSoundOf(C, SwordSounds));
				}
			}
			break;
		case ObjectState::HemmedIn:
			return;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
