#pragma once

#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	inline constexpr int32 JumpSoundVolume = 0x28;

	inline void Turn(FPlayer& P)
	{
		if (P.Input.X != 0)
		{
			P.Direction = P.Input.X < 0 ? int8{-1} : int8{1};
		}
	}

	inline int32 JumpSoundOf(FStepContext& C, const FPlayer& P)
	{
		if (IsFirstJazz(P))
		{
			return C.World.FirstJazz->JumpSound;
		}
		return P.Character == Character::Lori ? 0x12e + static_cast<int32>(C.Random() & 3) : 0x7d;
	}

	inline void PlayJumpSound(FStepContext& C, const FPlayer& P)
	{
		const int32 Sound = JumpSoundOf(C, P);
		C.PlaySoundAt(P.X, P.Y, Sound, JumpSoundVolume);
	}

	/** Letting go of the jump key ends the rise before its time. */
	inline void CutRise(FPlayer& P)
	{
		P.SpeedY += P.SpeedY < -0x10000 ? 0x8000 : P.SpeedY < -0x4000 ? 0x4000 : P.SpeedY < 0 ? -P.SpeedY : 0;
	}

	// PlayerActions.cpp
	void Fire(FStepContext& C, FPlayer& P);
	void Jump(FStepContext& C, int32 Index);
	void Rise(FStepContext& C, FPlayer& P);
}
