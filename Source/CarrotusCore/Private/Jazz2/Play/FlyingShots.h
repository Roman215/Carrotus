#pragma once

#include "Jazz2/Play/Objects.h"

namespace Carrotus::Jazz2
{
	/** What all shots do in the same way. */
	namespace Flight
	{
		constexpr int32 TileSpeed = 0x2000;

		/** What a shot has of its maker's speed; it is soon lost. */
		inline int32& Drift(FObject& Shot)
		{
			return Shot.Own[9];
		}
		inline void LoseDrift(FObject& Shot)
		{
			int32& Rest = Drift(Shot);
			Rest = Rest > TileSpeed ? Rest - TileSpeed : Rest < -TileSpeed ? Rest + TileSpeed : 0;
		}

		/** A shot that an object fired flies where that one looks. */
		inline void LeaveMaker(FStepContext& C, FObject& Shot)
		{
			if (Shot.Maker < ObjectMaker::FirstPlayer)
			{
				const FObject& Maker = C.Object(Shot.Maker);
				Shot.Direction = Maker.Direction;
				Shot.SpeedX = Maker.Direction * Shot.SpeedX + Maker.SpeedX;
				Shot.AccelerationX *= Shot.Direction;
			}
		}

		/** Its last animation begins with the next step. */
		inline void Burst(FObject& Shot)
		{
			Shot.State = ObjectState::Bursts;
			Shot.AnimationStep = 0;
			Shot.Counter = 0;
			Shot.LightType = 0;
		}

		/** Some walls throw shots back, a few times and not at once again. */
		inline bool Ricochets(const FStepContext& C, FObject& Shot)
		{
			constexpr uint32 NotBefore = 5;
			constexpr int32 MostRebounds = 8;
			return C.S.LastEvent == Event::Ricochet && static_cast<uint32>(Shot.SinceRebound()) >= NotBefore && Shot.Rebounds() < MostRebounds;
		}
		inline void Ricochet(FStepContext& C, FObject& Shot)
		{
			constexpr int32 FirstSound = 9;
			TurnBack(C, Shot);
			C.PlaySoundAt(Shot, FirstSound + static_cast<int32>(C.Random() & 3));
			Shot.SinceRebound() = 0;
			++Shot.Rebounds();
		}

		struct FBounce
		{
			bool bAcross;
			bool bUpright;
		};

		/** Whether something solid lies where a shot flies to. */
		inline FBounce MeetWalls(FStepContext& C, const FObject& O, int32 Side, int32 End)
		{
			const bool bAbove = C.TestPoint(O.X, O.Y - End) == 1;
			const bool bBelow = C.TestPoint(O.X, O.Y + End) == 1;
			const bool bLeft = C.TestPoint(O.X - Side, O.Y) == 1;
			const bool bRight = C.TestPoint(O.X + Side, O.Y) == 1;
			return {(O.SpeedX < 0 && bLeft) || (O.SpeedX > 0 && bRight), (O.SpeedY < 0 && bAbove) || (O.SpeedY > 0 && bBelow)};
		}

		inline void AnimateEachFourth(FStepContext& C, FObject& Shot)
		{
			if ((Shot.Counter & 3) == 0)
			{
				C.Animate(Shot);
				C.ShowStep(Shot);
			}
		}

		/** Whether a shot only ends in this step. */
		inline bool IsOver(const FObject& Shot)
		{
			return Shot.State == ObjectState::Defeated || Shot.State == ObjectState::FallsAsleep || Shot.State == ObjectState::Bursts;
		}
		/** It is gone, or shows its last animation. */
		inline void End(FStepContext& C, int32 Index)
		{
			if (C.Object(Index).State == ObjectState::Bursts)
			{
				Vanish(C, Index);
			}
			else
			{
				DeleteObject(C, Index);
			}
		}
	}
}
