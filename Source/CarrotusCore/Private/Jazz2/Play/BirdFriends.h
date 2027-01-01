#pragma once

#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	enum EBirdPart : int32
	{
		SitsInCage = 3,
		CageOpen = 4,
		FirstFeather = 6,
		Flies = 9,
		LosesFeathers = 10,
		LooksRound = 0x0b,
		SleepsIn = 0x0c,
		Sleeps = 0x0d,
		WakesUp = 0x0e,
		Preens = 0x0f,
		PreensOn = 0x10,
		PreensOver = 0x11,
		Sits = 0x12,
	};

	/** A bird that is free takes its first step beside its player. */
	void FlyAlong(FStepContext& C, int32 Index);
}
