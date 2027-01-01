#include "Jazz2/Play/FlyingShots.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	using namespace Flight;

	namespace
	{
		constexpr int32 WallSound = 0x61;
		constexpr int32 PlasmaSound = 0x5f;

		void DripAboveWater(FStepContext& C, const FObject& O, uint32 Seldom)
		{
			if ((C.Random() & Seldom) == 0 && O.Y < C.S.WaterLevel)
			{
				AddParticle(C, O.X, O.Y, ParticleKind::Drip);
			}
		}

		/** The number of steps between two puffs behind a shot. */
		int32 PuffTime(const FStepContext& C)
		{
			return C.World.PlayerCount == 1 ? 8 : 16;
		}
	}

	void StepShot(FStepContext& C, int32 Index)
	{
		constexpr int32 RangeVolume = 0x50;
		constexpr int32 WallVolume = 100;
		constexpr int32 PlasmaEndSound = 0x5e;
		constexpr int32 PlasmaPuff = 0x0c;
		constexpr int32 Most = 10 * Pixel;
		FObject& O = C.Object(Index);
		const bool bPlasma = O.Number == Thing::PlasmaBall;
		if (O.State == ObjectState::Starts)
		{
			LeaveMaker(C, O);
			O.State = ObjectState::Flies;
		}
		else if (IsOver(O))
		{
			if (O.State == ObjectState::Bursts)
			{
				O.Frozen = 0;
			}
			End(C, Index);
			return;
		}
		O.X += O.SpeedX + Drift(O);
		O.Y += O.SpeedY;
		LoseDrift(O);
		if (O.Counter > O.Range)
		{
			C.PlaySoundAt(O, bPlasma ? PlasmaSound : WallSound, RangeVolume);
			Burst(O);
		}
		O.SpeedX = std::clamp(O.SpeedX + O.AccelerationX, -Most, Most);
		O.SpeedY += O.AccelerationY;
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
				C.PlaySoundAt(O, bPlasma ? PlasmaSound : WallSound, WallVolume);
				Burst(O);
			}
		}
		++O.SinceRebound();
		if (Met == FStepContext::OutsideLevel)
		{
			O.State = ObjectState::Defeated;
		}
		if (O.State == ObjectState::Bursts && IsOfShield(O))
		{
			if (bPlasma && Met != 1)
			{
				C.PlaySoundAt(O, PlasmaEndSound);
			}
			ScatterSparks(C, O, static_cast<int32>(C.Random() & 3));
		}
		++O.Counter;
		if (O.Counter <= 2)
		{
			return;
		}
		AnimateEachFourth(C, O);
		C.Show(Index);
		if (O.Number == Thing::Ice)
		{
			DripAboveWater(C, O, 3);
		}
		else if (bPlasma && O.Counter % PuffTime(C) == 0)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Ammo, PlasmaPuff));
		}
	}

	void StepPoweredIce(FStepContext& C, int32 Index)
	{
		constexpr int32 Volume = 0x3a;
		constexpr int32 Turn = 0x40;
		FObject& O = C.Object(Index);
		int32& Angle = O.Own[2];
		if (O.State == ObjectState::Starts)
		{
			LeaveMaker(C, O);
			O.State = ObjectState::Flies;
		}
		else if (IsOver(O))
		{
			if (O.State == ObjectState::Bursts)
			{
				O.Frozen = 0;
			}
			End(C, Index);
			return;
		}
		const bool bUpwards = O.SpeedX == 0;
		O.X += (bUpwards ? Sine(Angle) : O.SpeedX) + Drift(O);
		O.Y += bUpwards ? O.SpeedY : Sine(Angle);
		Angle += Turn;
		LoseDrift(O);
		if (O.Counter > O.Range)
		{
			C.PlaySoundAt(O, WallSound, Volume);
			Burst(O);
		}
		O.SpeedX += O.AccelerationX;
		O.SpeedY += O.AccelerationY;
		const int32 Met = C.TestPoint(O.X, O.Y);
		if (Met == 1)
		{
			if (Ricochets(C, O))
			{
				Ricochet(C, O);
			}
			else
			{
				C.PlaySoundAt(O, WallSound, Volume);
				Burst(O);
			}
		}
		++O.SinceRebound();
		if (Met == FStepContext::OutsideLevel)
		{
			O.State = ObjectState::Defeated;
		}
		AnimateEachFourth(C, O);
		++O.Counter;
		if (O.Counter > 3)
		{
			C.Show(Index);
			if (O.Number == Thing::PoweredIce)
			{
				DripAboveWater(C, O, 1);
			}
		}
	}

	void StepShieldShot(FStepContext& C, int32 Index)
	{
		constexpr int32 Lift = 0x800;
		constexpr int32 ComesNearAfter = 0x14;
		constexpr int32 TooNear = 32 * 32;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.SpeedY = Sine(C.S.Steps * 0x20 - 0x1f + static_cast<int32>(C.Random() & 0x3f));
			O.State = ObjectState::Flies;
		}
		else if (O.State == ObjectState::Defeated || O.State == ObjectState::FallsAsleep)
		{
			DeleteObject(C, Index);
			return;
		}
		else if (O.State == ObjectState::Flies)
		{
			O.X += O.SpeedX + Drift(O);
			O.Y += O.SpeedY;
			LoseDrift(O);
			O.SpeedY -= Lift;
			O.SpeedX += O.AccelerationX;
			if (O.Counter > ComesNearAfter && O.Maker >= ObjectMaker::FirstPlayer)
			{
				const FPlayer& P = C.Player(O.Maker - ObjectMaker::FirstPlayer);
				const int32 Across = (P.X - O.X) / Pixel;
				const int32 Down = (P.Y - O.Y) / Pixel;
				if (Across * Across + Down * Down < TooNear)
				{
					O.SpeedX = -(O.SpeedX / 2);
					O.X += O.SpeedX;
					O.SpeedY = -O.SpeedY;
					O.AccelerationX = -O.AccelerationX;
				}
			}
			const FBounce Met = MeetWalls(C, O, 4 * Pixel, 4 * Pixel);
			if (Met.bUpright)
			{
				O.SpeedY = -O.SpeedY;
			}
			if (Met.bAcross)
			{
				O.SpeedX = -(O.SpeedX / 2);
				O.AccelerationX = -O.AccelerationX;
			}
		}
		else if (O.State == ObjectState::Bursts && (O.Counter & 3) == 0)
		{
			++O.AnimationStep;
		}
		if ((O.Counter & 7) == 0)
		{
			++O.AnimationStep;
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			DeleteObject(C, Index);
			return;
		}
		C.ShowStep(O);
		++O.Counter;
		if (O.Counter >= 9)
		{
			C.Show(Index);
		}
	}

	void StepPepper(FStepContext& C, int32 Index)
	{
		constexpr int32 Flying = 0x09;
		constexpr int32 Ending = 0x0a;
		constexpr int32 LastStep = 0x36;
		constexpr int32 EndTime = 0x10;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.Own[2] = 0;
			O.State = ObjectState::Flies;
			O.AnimationStep = 0;
			O.Animation = C.AnimationOf(AnimationSet::Ammo, Flying);
			C.ShowStep(O);
			[[fallthrough]];
		case ObjectState::Flies:
			O.SpeedX += O.AccelerationX;
			++O.Counter;
			O.X += O.SpeedX + Drift(O);
			LoseDrift(O);
			O.SpeedY += O.AccelerationY;
			O.Y += O.SpeedY;
			if (O.Counter > LastStep || C.TestPoint(O.X, O.Y) != 0)
			{
				O.State = ObjectState::Bursts;
				O.Animation = C.AnimationOf(AnimationSet::Ammo, Ending);
				O.Frame = C.FrameAt(O.Animation, 0);
				O.Counter = 0;
				O.Light = 2;
				O.LightType = 1;
			}
			C.Show(Index);
			break;
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			break;
		case ObjectState::Bursts:
			++O.Counter;
			O.Frame = C.FrameAt(O.Animation, O.Counter >> 2);
			if (O.Counter < EndTime)
			{
				C.Show(Index);
			}
			else
			{
				DeleteObject(C, Index);
			}
			break;
		default:
			break;
		}
	}

	void StepElectro(FStepContext& C, int32 Index)
	{
		constexpr int32 Bolt = 0x50;
		constexpr int32 LastStep = 0x36;
		constexpr int32 Turn = 0x20;
		constexpr int32 Bolts = 8;
		constexpr int32 Apart = 0x60;
		FObject& O = C.Object(Index);
		int32& Angle = O.Own[2];
		if (O.State == ObjectState::Starts)
		{
			Angle = 0;
			O.State = ObjectState::Flies;
			O.AnimationStep = 0;
			O.Animation = C.AnimationOf(AnimationSet::Ammo, Bolt);
			C.ShowStep(O);
			O.Light = 3;
			O.LightType = 1;
		}
		else if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		else if (O.State != ObjectState::Flies)
		{
			return;
		}
		if (++O.Counter > LastStep)
		{
			O.State = ObjectState::Bursts;
		}
		O.SpeedX += O.AccelerationX;
		O.SpeedY += O.AccelerationY;
		O.X += Drift(O) + O.SpeedX;
		O.Y += O.Own[10] + O.SpeedY;
		Angle += O.Direction < 1 ? -Turn : Turn;
		const int32 Radius = O.Counter * 8 + 0x40;
		const int32 First = Angle + Index * 0x80;
		for (int32 Each = 0; Each < Bolts; ++Each)
		{
			const int32 Across = Cosine(First + Each * Apart) * Radius / 64;
			const int32 Down = Sine(First + Each * Apart) * Radius / 64;
			C.ShowFrame(O.X + Across, O.Y + Down, 3, 0, EDrawMode::Plain, 0, O.Frame, PartKey(Index, Each));
			if ((C.Random() & 3) == 0)
			{
				AddSparkWithSpeed(C, O.X + Across, O.Y + Down, Across / 4, Down / 4);
			}
		}
	}

	void StepThrownBall(FStepContext& C, int32 Index)
	{
		constexpr int32 FlyingSound = 0x13e;
		constexpr int32 LandingSound = 0x13d;
		constexpr int32 Splash = 1;
		constexpr uint8 FliesFor = 0x23;
		constexpr int32 Most = 6 * Pixel;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			const FObject& Maker = C.Object(O.Maker);
			O.Direction = Maker.Direction;
			O.SpeedX = Maker.Direction * O.SpeedX + Maker.SpeedX;
			O.State = ObjectState::Flies;
			O.AccelerationX *= O.Direction;
			O.Range = FliesFor;
		}
		else if (IsOver(O))
		{
			if (O.State == ObjectState::Bursts)
			{
				O.Frozen = 0;
			}
			End(C, Index);
			return;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		C.HoldSound(O, FlyingSound);
		if (++O.Counter > O.Range)
		{
			Burst(O);
			O.LastAnimation = C.AnimationOf(AnimationSet::Monkey, Splash);
		}
		O.SpeedX = std::clamp(O.SpeedX, -Most, Most);
		O.SpeedY = std::clamp(O.SpeedY + GravityAt(C, O.Y), -Most, Most);
		const int32 Met = C.TestPoint(O.X, O.Y);
		if (Met == 1)
		{
			O.State = ObjectState::Bursts;
			O.Animation = O.LastAnimation;
			O.AnimationStep = 0;
			C.PlaySoundAt(O, LandingSound);
		}
		else if (Met == FStepContext::OutsideLevel)
		{
			DeleteObject(C, Index);
		}
		O.AnimationStep = static_cast<int8>(O.Counter / 4 % std::max(C.FrameCount(O.Animation), 1));
		C.ShowStep(O);
		C.Show(Index);
	}
}
