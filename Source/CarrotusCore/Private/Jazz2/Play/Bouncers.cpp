#include "Jazz2/Play/FlyingShots.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	using namespace Flight;

	namespace
	{
		constexpr int32 BounceSound = 0x48;
		constexpr uint8 Bounces = 9;

		/** False when a bouncing shot has nothing more to do in this step. */
		bool FlyBouncer(FStepContext& C, int32 Index, int32 MostX, int32 MostY)
		{
			FObject& O = C.Object(Index);
			if (O.State == ObjectState::Starts)
			{
				LeaveMaker(C, O);
				O.State = Bounces;
			}
			else if (IsOver(O))
			{
				End(C, Index);
				return false;
			}
			O.X += O.SpeedX + Drift(O);
			O.Y += O.SpeedY;
			LoseDrift(O);
			O.SpeedX += O.AccelerationX;
			O.SpeedY += O.AccelerationY + GravityAt(C, O.Y);
			if (O.Counter > O.Range)
			{
				Burst(O);
			}
			O.SpeedX = std::clamp(O.SpeedX, -MostX, MostX);
			O.SpeedY = std::clamp(O.SpeedY, -MostY, MostY);
			return true;
		}

		void EndBounces(FStepContext& C, int32 Index, int32 Most)
		{
			FObject& O = C.Object(Index);
			if (O.Own[2] > Most)
			{
				Burst(O);
				O.Counter = -1;
			}
			++O.Counter;
			AnimateEachFourth(C, O);
			if (O.Counter >= 7)
			{
				C.Show(Index);
			}
		}
	}

	void StepBouncer(FStepContext& C, int32 Index)
	{
		constexpr int32 Volume = 0x28;
		constexpr int32 MostBounces = 0x10;
		if (!FlyBouncer(C, Index, 8 * Pixel, 4 * Pixel))
		{
			return;
		}
		FObject& O = C.Object(Index);
		const FBounce Met = MeetWalls(C, O, 2 * Pixel, 4 * Pixel);
		if (Met.bUpright)
		{
			++O.Own[2];
			if (O.SpeedY > 0)
			{
				O.Y -= O.SpeedY;
			}
			O.SpeedY = O.SpeedY * -7 / 8;
		}
		if (Met.bAcross)
		{
			++O.Own[2];
			O.SpeedX = O.SpeedX * -7 / 8;
			O.AccelerationX = -O.AccelerationX;
		}
		if (Met.bUpright || Met.bAcross)
		{
			C.PlaySoundAt(O, BounceSound, Volume);
		}
		EndBounces(C, Index, MostBounces);
	}

	void StepPoweredBouncer(FStepContext& C, int32 Index)
	{
		constexpr int32 MostBounces = 0x20;
		if (!FlyBouncer(C, Index, 6 * Pixel, 6 * Pixel))
		{
			return;
		}
		FObject& O = C.Object(Index);
		const FBounce Met = MeetWalls(C, O, 2 * Pixel, 4 * Pixel);
		if (Met.bUpright)
		{
			++O.Own[2];
			O.SpeedY = O.SpeedY < 0 ? -((static_cast<int32>(C.Random() & 7) + 9) * O.SpeedY / 8) : O.SpeedY * -9 / 8;
		}
		if (Met.bAcross)
		{
			++O.Own[2];
			O.SpeedX = O.SpeedX * -9 / 8;
			if ((C.Random() & 3) == 0)
			{
				O.AccelerationX = -O.AccelerationX;
			}
		}
		if (Met.bUpright || Met.bAcross)
		{
			C.PlaySoundAt(O, BounceSound);
		}
		EndBounces(C, Index, MostBounces);
	}
}
