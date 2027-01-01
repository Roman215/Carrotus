#pragma once

#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	/** Steps after the last shot for which the weapon stays raised, beside the weapon's own. */
	inline constexpr int32 LowersAfter = 10;

	inline int32 PixelsPerStep(int32 Speed)
	{
		return std::abs(Speed) / Pixel;
	}

	/** A shot's pose while the weapon fires, then the one after it. */
	inline void ShowShot(FStepContext& C, FPlayer& P, int32 Shoots, int32 After)
	{
		if (P.SinceFire > P.FireDelay + LowersAfter)
		{
			Show(C, P, After, 5);
		}
		else
		{
			Show(C, P, Shoots, P.FireDelay / 2);
		}
	}

	inline void ShowWalk(FStepContext& C, FPlayer& P, int32 StepsPerFrame, bool bMayRunFast)
	{
		const int32 Speed = std::abs(P.SpeedX);
		if (P.ReversedTime != 0)
		{
			Show(C, P, Pose::WalksDizzy, 6);
		}
		else if (bMayRunFast && Speed >= 0x80000 && P.RunCharge != 0)
		{
			Show(C, P, Pose::RunsFast, StepsPerFrame);
		}
		else
		{
			const bool bWalks = MovesFirstWay(C, P) ? Speed < 0x40000 : Speed <= 0x40000;
			Show(C, P, bWalks ? Pose::Walks : Pose::Runs, StepsPerFrame);
		}
	}

	// RabbitOnGround.cpp
	void AnimateOnGround(FStepContext& C, int32 Index);

	// RabbitInAir.cpp
	void AnimateInAir(FStepContext& C, FPlayer& P);
	void AnimateSpring(FStepContext& C, FPlayer& P);
	void AnimateHanging(FStepContext& C, FPlayer& P);
	void AnimateSpecial(FStepContext& C, FPlayer& P);
	void AnimateRiding(FStepContext& C, FPlayer& P);
	void AnimateSwinging(FStepContext& C, FPlayer& P);
	void AnimateSwimming(FStepContext& C, FPlayer& P);
}
