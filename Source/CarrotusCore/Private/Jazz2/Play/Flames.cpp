#include "Jazz2/Play/FlyingShots.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	using namespace Flight;

	namespace
	{
		/** Along the ground of its flight a flame slows down; Own[2] is how far below its player it came out. */
		void FlyFlame(FStepContext& C, int32 Index)
		{
			constexpr int32 Drag = 0x400;
			constexpr int32 Most = 6 * Pixel;
			constexpr int32 SeenAfter = 8;
			FObject& O = C.Object(Index);
			const auto Slow = [](int32 Speed) { return Speed > Drag ? Speed - Drag : Speed < -Drag ? Speed + Drag : 0; };
			if (O.Direction != 0)
			{
				O.SpeedX = std::abs(O.SpeedX) > Most ? std::clamp(O.SpeedX, -Most, Most) : Slow(O.SpeedX);
				O.X += Drift(O) + O.SpeedX;
				O.SpeedY += O.AccelerationY;
				O.Y += O.SpeedY;
			}
			else
			{
				O.SpeedY = Slow(O.SpeedY);
				O.Y += O.SpeedY;
				O.SpeedX += O.AccelerationX;
				O.X += O.SpeedX;
			}
			if (const int32 Met = C.TestPoint(O.X, O.Y); Met == 0)
			{
				if ((O.Counter & 7) == 0)
				{
					++O.AnimationStep;
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					DeleteObject(C, Index);
					return;
				}
			}
			else
			{
				O.SpeedX = 0;
				O.AccelerationX = 0;
				O.SpeedY = 0;
				O.AccelerationY = 0;
				O.Counter = O.Counter == 0 ? 3 : O.Counter;
				O.State = ObjectState::Defeated;
				if (Met != FStepContext::OutsideLevel)
				{
					O.State = ObjectState::Bursts;
					O.Counter = 4;
				}
			}
			C.ShowStep(O);
			++O.Counter;
			if (O.Counter > SeenAfter)
			{
				C.Show(Index);
				O.LightType = 1;
			}
			else if (O.Maker >= ObjectMaker::FirstPlayer)
			{
				O.Y = C.Player(O.Maker - ObjectMaker::FirstPlayer).Y - O.Own[2];
			}
		}

		void StartFlame(FStepContext& C, FObject& O)
		{
			if (O.Maker < ObjectMaker::FirstPlayer)
			{
				O.Own[2] = -4 * Pixel;
				LeaveMaker(C, O);
			}
			else
			{
				O.Own[2] = C.Player(O.Maker - ObjectMaker::FirstPlayer).Y - O.Y;
			}
			(O.Direction != 0 ? O.AccelerationY : O.AccelerationX) = static_cast<int32>(C.Random() & 3) * 0x400 - 0x400;
			O.State = ObjectState::Flies;
		}
	}

	void StepFlame(FStepContext& C, int32 Index)
	{
		constexpr int32 Bubble = 2;
		constexpr int32 BurnsTwice = 2;
		FObject& O = C.Object(Index);
		if (O.Y > C.S.WaterLevel)
		{
			O.Animation = C.AnimationOf(AnimationSet::Bubbles, Bubble);
			O.Y -= 4 * Pixel;
			O.X += O.Direction * 8 * Pixel;
			O.SpeedX /= 2;
			O.Behaviour = EBehaviour::AirBubble;
			O.Traits = ObjectTrait::Untouched;
			O.Class = ObjectClass::Target;
			O.Light = 0;
			O.LightType = 0;
			return;
		}
		switch (O.State)
		{
		case ObjectState::Starts:
			StartFlame(C, O);
			break;
		case ObjectState::Flies:
		case ObjectState::Frozen:
			FlyFlame(C, Index);
			break;
		case ObjectState::Bursts:
			if (O.Number == Thing::PoweredFlame)
			{
				O.Animation = C.AnimationOf(AnimationSet::Ammo, 0);
				O.Counter = std::min(O.Counter, BurnsTwice);
				StepBurningFlame(C, Index);
				break;
			}
			[[fallthrough]];
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			break;
		default:
			break;
		}
	}
}
