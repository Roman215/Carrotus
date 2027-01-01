#pragma once

#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	inline constexpr int32 FastestFall = 0xc0000;

	struct FMove
	{
		int32 X = 0;
		int32 Y = 0;
	};

	// PlayerSpeeds.cpp
	void EnterWater(FStepContext& C, FPlayer& P);
	FMove MoveOf(FStepContext& C, FPlayer& P);
	void RideBelt(FStepContext& C, FPlayer& P, FMove& Move);
	void FeelWind(FStepContext& C, FPlayer& P, FMove& Move);
}
