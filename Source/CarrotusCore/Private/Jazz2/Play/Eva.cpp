#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	/** She kisses frogs, who are then what they were before. */
	void StepEva(FStepContext& C, int32 Index)
	{
		constexpr uint8 Kisses = 0x10;
		constexpr int32 Blinks = 0;
		constexpr int32 Stands = 1;
		constexpr int32 Bends = 2;
		constexpr int32 GetsUp = 3;
		constexpr int32 StepsPerFrame = 8;
		constexpr int32 KissStep = 11;
		constexpr int32 ChangeTime = 0x8c;
		constexpr int32 Beside = 32 * Pixel;
		FObject& O = C.Object(Index);
		int32& Kissed = O.Own[2];
		const auto Shows = [&](int32 Animation) { return O.Animation == C.AnimationOf(AnimationSet::Eva, Animation); };
		const auto NearestFrog = [&]
		{
			int32 Nearest = -1;
			int32 Best = 0x100;
			for (int32 Each = 0; Each < MostPlayers; ++Each)
			{
				const FPlayer& P = C.Player(Each);
				const int32 X = (P.X - (O.X - Beside)) / Pixel;
				const int32 Y = (P.Y - O.Y) / Pixel;
				if (P.bPlays && P.Character == Character::Frog && X * X + Y * Y < Best)
				{
					Nearest = Each;
					Best = X * X + Y * Y;
				}
			}
			return Nearest;
		};
		if (O.State == ObjectState::Starts)
		{
			StandOnGround(C, Index);
			O.State = EnemyState::Waits;
		}
		if (O.State == EnemyState::Waits)
		{
			if (const int32 Frog = NearestFrog(); Frog >= 0)
			{
				Kissed = Frog;
				O.State = Kisses;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Eva, Bends);
			}
			else if (Shows(Blinks))
			{
				if (AnimateAfter(C, O, StepsPerFrame))
				{
					ChangeTo(C, O, AnimationSet::Eva, Stands);
				}
			}
			else
			{
				++O.Counter;
				if ((C.Random() & 0x3f) == 0)
				{
					O.Counter = 0;
					ChangeTo(C, O, AnimationSet::Eva, Blinks);
				}
			}
			C.ShowStep(O);
			C.Show(Index);
		}
		else if (O.State == Kisses)
		{
			FPlayer& P = C.Player(Kissed);
			P.X = O.X - Beside;
			P.Y = O.Y + 10 * Pixel;
			P.SpeedX = 0;
			P.SpeedY = 0;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
			P.Helpless = 2;
			const bool bBends = Shows(Bends);
			const bool bEnds = AnimateAfter(C, O, StepsPerFrame);
			if (bBends && O.Counter == 0 && O.AnimationStep == KissStep)
			{
				C.PlaySoundAt(O, OneSoundOf(C, std::array{0xce, 0xcf, 0xd0, 0xd1}));
			}
			if (bEnds && bBends)
			{
				ChangeTo(C, O, AnimationSet::Eva, GetsUp);
				P.Character = P.OwnCharacter;
				P.FrogTime = ChangeTime;
			}
			else if (bEnds)
			{
				O.State = EnemyState::Waits;
				ChangeTo(C, O, AnimationSet::Eva, Stands);
			}
			C.ShowStep(O);
			C.Show(Index);
		}
		else
		{
			StepAsUsual(C, Index);
		}
	}
}
