#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		bool IsOver(const FObject& O)
		{
			return O.State == ObjectState::FallsAsleep || O.State == ObjectState::Defeated;
		}

		/** Throws a piece anywhere and begins its animation anywhere. */
		void Scatter(FStepContext& C, FObject& O)
		{
			const auto Draw = [&C](int32 Middle) { return static_cast<int32>(C.Random() & 0x7fff) - Middle; };
			O.X += Draw(0x3fff);
			O.Y -= Draw(-0x4000);
			O.SpeedX = Draw(0x3fff) * 16;
			O.SpeedY = Draw(0x4000) * 16;
			if (O.Y > C.S.WaterLevel)
			{
				O.SpeedX /= 4;
				O.SpeedY /= 4;
			}
			if (O.SpeedX < 0)
			{
				O.Direction = -1;
			}
			O.State = ObjectState::Settles;
			O.AnimationStep = static_cast<int8>(static_cast<int32>(C.Random() & 0x3fff) % std::max(C.FrameCount(O.Animation), 1));
		}

		/** Its next picture, and its end where nobody is near. */
		void ShowPiece(FStepContext& C, int32 Index)
		{
			FObject& O = C.Object(Index);
			if (!IsNearPlayers(C, O.X, O.Y))
			{
				DeleteObject(C, Index);
			}
			C.ShowStep(O);
			C.Show(Index);
		}

		void AnimateSlowly(FStepContext& C, FObject& O)
		{
			if ((C.S.Steps & 3) == 0)
			{
				C.Animate(O);
			}
		}

		bool IsOnGround(FStepContext& C, const FObject& O)
		{
			return C.TestPoint(O.X, O.Y + 5 * Pixel) != 0;
		}
	}

	void StepIdle(FStepContext&, int32)
	{
	}

	void StepFlashOfLight(FStepContext& C, int32 Index)
	{
		constexpr int8 Brightest = 0x20;
		if (++C.Object(Index).Light > Brightest)
		{
			DeleteObject(C, Index);
		}
	}

	void StepVanishing(FStepContext& C, int32 Index)
	{
		Vanish(C, Index);
	}

	void StepEffect(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		++O.Counter;
		if ((O.Counter & 3) == 0 && ++O.AnimationStep >= C.FrameCount(O.Animation))
		{
			DeleteObject(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void StepIceShard(FStepContext& C, int32 Index)
	{
		constexpr int32 LeastBounce = 0x1000;
		FObject& O = C.Object(Index);
		if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			Scatter(C, O);
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (IsOnGround(C, O))
		{
			if (const int32 BouncingSound = O.Own[7]; BouncingSound != 0)
			{
				C.PlaySoundAt(O, BouncingSound);
			}
			O.SpeedY = -(O.SpeedY / 2);
			if (std::abs(O.SpeedY) < LeastBounce)
			{
				DeleteObject(C, Index);
			}
		}
		else
		{
			O.SpeedY += GravityAt(C, O.Y);
		}
		AnimateSlowly(C, O);
		ShowPiece(C, Index);
	}

	void StepDebris(FStepContext& C, int32 Index)
	{
		constexpr int32 LeastBounce = 0x4000;
		constexpr int32 HighestRate = 22050;
		FObject& O = C.Object(Index);
		if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			Scatter(C, O);
		}
		if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
			ShowPiece(C, Index);
			return;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (IsOnGround(C, O))
		{
			if (const int32 BouncingSound = O.Own[7]; BouncingSound != 0)
			{
				C.PlaySoundAt(O, BouncingSound, std::abs(O.SpeedY / 0x2000) + 0x20, HighestRate - static_cast<int32>(C.Random() & 0xfff));
			}
			O.SpeedY = -(O.SpeedY / 2);
			if (std::abs(O.SpeedY) < LeastBounce)
			{
				DeleteObject(C, Index);
			}
		}
		else
		{
			O.SpeedY += GravityAt(C, O.Y);
		}
		AnimateSlowly(C, O);
		ShowPiece(C, Index);
	}

	void StepLandingPiece(FStepContext& C, int32 Index)
	{
		constexpr int32 QueenPiece = 4;
		constexpr int32 LandingSound = 0x42;
		FObject& O = C.Object(Index);
		if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			Scatter(C, O);
		}
		if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
			ShowPiece(C, Index);
			return;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		// It stops where it first meets the ground, and then falls on through it.
		if (O.Counter == 0 && IsOnGround(C, O))
		{
			O.SpeedY = 0;
			O.State = ObjectState::Flies;
			O.Counter = 1;
			if (O.Animation == C.AnimationOf(AnimationSet::Queen, QueenPiece))
			{
				C.PlaySoundAt(O, LandingSound, 0x32);
			}
		}
		else
		{
			O.SpeedY += GravityAt(C, O.Y);
		}
		AnimateSlowly(C, O);
		ShowPiece(C, Index);
	}

	void StepSinkingPiece(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			if (O.SpeedX < 0)
			{
				O.Direction = -1;
			}
			O.State = ObjectState::Flies;
			O.Y += 20 * Pixel;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		const bool bUnderWater = O.Y > C.S.WaterLevel;
		O.SpeedY = std::min(O.SpeedY + C.S.Gravity / (bUnderWater ? 8 : 2), bUnderWater ? Pixel : 4 * Pixel);
		AnimateSlowly(C, O);
		ShowPiece(C, Index);
	}

	void StepSwayingPiece(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		int32& Angle = O.Own[2];
		int32& Age = O.Own[3];
		if (IsOver(O))
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			Angle = static_cast<int32>(C.Random() & 0x7f) + (O.Direction < 0 ? 0x200 : 0);
			Age = static_cast<int32>(C.Random() & 0x7f);
			O.State = ObjectState::Flies;
			O.AnimationStep = static_cast<int8>(Age % std::max(C.FrameCount(O.Animation), 1));
		}
		++Age;
		++Angle;
		O.SpeedX = Sine(Angle);
		O.SpeedY += O.AccelerationY;
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if ((Age & 7) == 0)
		{
			++O.AnimationStep;
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void StepAirBubble(FStepContext& C, int32 Index)
	{
		constexpr int32 MayBurstAfter = 70;
		constexpr int32 FastestAside = 8 * Pixel;
		constexpr int32 FastestUp = 2 * Pixel;
		FObject& O = C.Object(Index);
		const int32 Across = C.World.ScreenWidth * Pixel;
		const int32 Down = C.World.ScreenHeight * Pixel;
		// Whatever ends it, it is still seen in this step.
		if (std::ranges::none_of(C.S.Players, [&](const FPlayer& P)
		{
			return P.bPlays && O.X >= P.X - Across && O.X <= P.X + Across && O.Y >= P.Y - Down && O.Y <= P.Y + Down;
		}))
		{
			DeleteObject(C, Index);
		}
		if (C.TestPoint(O.X, O.Y - 4 * Pixel) != 0 && O.Counter > MayBurstAfter)
		{
			DeleteObject(C, Index);
		}
		O.SpeedY = std::max(O.SpeedY - 0x1000, -FastestUp);
		O.Y += O.SpeedY;
		if (O.Y < C.S.WaterLevel)
		{
			DeleteObject(C, Index);
		}
		if (C.EventAt(TileOf(O.X), TileOf(O.Y)) == Event::WindLeft)
		{
			const int32 Wind = C.EventParameter(TileOf(O.X), TileOf(O.Y), 0, -8);
			O.SpeedX = std::clamp(O.SpeedX + (Wind == 0 ? -0x8000 : Wind * 0x2000), -FastestAside, FastestAside);
		}
		else
		{
			O.SpeedX += static_cast<int32>(C.Random() & 0x1fff) - 0xfff;
		}
		O.X += O.SpeedX;
		++O.Counter;
		C.ShowStep(O);
		C.Show(Index);
	}

	void StepSteam(FStepContext& C, int32 Index)
	{
		constexpr int32 Rests = 0x60;
		constexpr int32 HissingSound = 0x1bd;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Flies;
			O.X -= 8 * Pixel;
			PutOnGround(C, Index);
			O.Y += 2 * Pixel;
			O.AnimationStep = 0;
			// Neighbours take turns.
			O.Counter = (TileOf(O.X) & 3) << 5;
		}
		if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		if (O.Counter >= Rests)
		{
			if (O.Counter == Rests)
			{
				C.PlaySoundAt(O, HissingSound);
			}
			if ((O.Counter & 3) == 3 && ++O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.Counter = 0;
				O.AnimationStep = 0;
				return;
			}
			C.ShowStep(O);
			C.Show(Index);
		}
		++O.Counter;
	}

	void StepBurningFlame(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.Y > C.S.WaterLevel)
		{
			DeleteObject(C, Index);
			return;
		}
		if (((C.S.Steps ^ Index) & 7) == 0)
		{
			++O.AnimationStep;
		}
		if ((C.Random() & 7) == 0)
		{
			AddParticle(C, O.X, O.Y - 4 * Pixel, ParticleKind::Smoke);
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
			if (--O.Counter < 1)
			{
				DeleteObject(C, Index);
			}
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
