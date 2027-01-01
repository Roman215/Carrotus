#pragma once

#include "Jazz1/Play/PlayContext.h"
#include "Jazz1/Play/Touch.h"

namespace Carrotus::Jazz1
{
	/** How much further ahead than Jazz's a guest's weapon ends in columns, and how much higher up in rows, or the bird over a guest is only seen to fly. */
	struct FGuestGun
	{
		int32 Ahead = 0;
		int32 Above = 0;
		int32 SeenAbove = 0;
	};

	/** Fires a weapon from a point; the player's or an object's. Direction counts by its sign. */
	void Fire(FPlayContext& C, bool bPlayer, uint8 Kind, int32 Direction, int32 Y, int32 Column, const FGuestGun& Gun = {});

	/**
	 * An object above the player takes aim and drops what it has where it would hit, if bMayFire. The direction it goes on
	 * in: towards the place it can hit from.
	 */
	int8 AimAtPlayer(FPlayContext& C, bool bMayFire, uint8 Kind, int32 Direction, int32 Y, int32 Column);

	/** Whether an object is there, lives, and is touched by a shot's box. */
	bool CanHit(const FPlayContext& C, const FBox& Box, std::size_t Index);

	/** Moves every shot and settles what it hits. */
	void StepShots(FPlayContext& C);
}
