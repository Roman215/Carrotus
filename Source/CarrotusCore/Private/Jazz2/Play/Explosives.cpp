#include "Jazz2/Play/Explosives.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace Blast;
	using namespace Flight;

	namespace
	{
		constexpr int32 BombReach = 10000;
		constexpr int32 RocketSound = 8;

		void FlyRocket(FStepContext& C, int32 Index)
		{
			constexpr int32 SeenAfter = 8;
			constexpr int32 Puff = 0x47;
			FObject& O = C.Object(Index);
			O.X += O.SpeedX + Drift(O);
			O.Y += O.SpeedY;
			LoseDrift(O);
			O.SpeedX += O.AccelerationX;
			O.SpeedY += O.AccelerationY;
			if (O.Counter > O.Range)
			{
				Burst(O);
			}
			const int32 Met = C.TestPoint(O.X, O.Y);
			if (Met == 1)
			{
				if (Ricochets(C, O))
				{
					O.X -= Drift(O);
					Ricochet(C, O);
				}
				else
				{
					Burst(O);
				}
			}
			++O.SinceRebound();
			if (Met == FStepContext::OutsideLevel)
			{
				O.State = ObjectState::Defeated;
			}
			++O.Counter;
			if ((O.Counter & 3) == 0)
			{
				C.Animate(O);
			}
			C.ShowStep(O);
			if (O.Counter <= SeenAfter)
			{
				return;
			}
			if (O.Counter % (C.World.PlayerCount == 1 ? 8 : 16) == 0)
			{
				if (O.Y > C.S.WaterLevel)
				{
					AddObject(C, O.X, O.Y, Thing::Breath, 0);
				}
				else
				{
					AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Ammo, Puff));
				}
			}
			C.Show(Index);
		}
	}

	void StepRocket(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			LeaveMaker(C, O);
			O.State = FliesAfter;
			break;
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			break;
		case ObjectState::Bursts:
			if (O.Class != ObjectClass::Vanishing)
			{
				BeginBlast(C, Index, RocketReach);
				if (O.Number == Thing::PoweredRocket)
				{
					AddFlash(C, O.X, O.Y);
				}
				C.PlaySoundAt(O, RocketSound, Loud);
			}
			Explode(C, Index);
			break;
		case FliesAfter:
		case ObjectState::Frozen:
			FlyRocket(C, Index);
			break;
		default:
			break;
		}
	}

	namespace
	{
		bool IsXmasBomb(const FStepContext& C, const FObject& O)
		{
			return O.Animation == C.AnimationOf(AnimationSet::XmasLizard, 1);
		}

		/** Its next picture; true when its time is up. */
		bool ShowBomb(FStepContext& C, int32 Index)
		{
			FObject& O = C.Object(Index);
			O.AnimationStep = static_cast<int8>(IsXmasBomb(C, O) && O.SpeedY == 0 ? 0 : (C.S.Steps >> 2) % std::max(C.FrameCount(O.Animation), 1));
			C.ShowStep(O);
			C.Show(Index);
			return ++O.Counter > O.Range;
		}

		void FlyBomb(FStepContext& C, int32 Index)
		{
			constexpr int32 Knees = 0x10;
			FObject& O = C.Object(Index);
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			const FLoadedFrame& Frame = C.FrameOf(O);
			const int32 Forward = O.SpeedX < 0 ? -Pixel : Pixel;
			if (C.TestPoint(O.X + (Frame.Width / 2 + Frame.Hot.X) * Forward, O.Y + (Frame.Height + Frame.Hot.Y) * Pixel) == 0)
			{
				O.SpeedY += GravityAt(C, O.Y);
			}
			else
			{
				O.AccelerationY = 0;
				O.SpeedY = 0;
				O.State = ObjectState::Walks;
				if (!IsXmasBomb(C, O))
				{
					O.Animation = C.AnimationOf(AnimationSet::Ammo, 1);
				}
			}
			if (C.TestPoint(O.X + (Frame.Hot.X + Frame.Width) * Forward, O.Y + (Frame.Height - Knees + Frame.Hot.Y) * Pixel) != 0)
			{
				O.SpeedX = -(O.SpeedX / 2);
			}
		}
	}

	void StepBomb(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Walks;
			O.Counter = 0;
			break;
		case ObjectState::Walks:
			if (ShowBomb(C, Index))
			{
				O.State = ObjectState::Bursts;
			}
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case ObjectState::Flies:
			FlyBomb(C, Index);
			if (ShowBomb(C, Index))
			{
				O.State = ObjectState::Bursts;
				O.AnimationStep = 0;
				C.PlaySoundAt(O, RocketSound, Loud);
				BlastPlayers(C, Index, BombReach);
			}
			break;
		case ObjectState::Bursts:
			if (O.Class != ObjectClass::Vanishing)
			{
				BeginBlast(C, Index, BombReach);
				C.PlaySoundAt(O, BlastSound, Loud);
			}
			O.Frozen = 0;
			Explode(C, Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}
}
