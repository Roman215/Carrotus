#pragma once

#include "Jazz2/Play/StepContext.h"

#include <optional>

/** The first game's weapons in this one: each stands for one of its own, with whose ammunition it is loaded, and fires by the first game's rules. */
namespace Carrotus::Jazz2
{
	/** Whether what the player holds is one of them. */
	bool FiresFirstWeapon(const FPlayWorld& World, const FPlayer& P);
	/** For how many steps a held key waits for their next shot; nothing where it takes another press: until something for fast fire has been taken, or if the player wants it so. */
	std::optional<int32> WaitToFire(const FPlayWorld& World, const FPlayer& P);
	/** What a shot of the weapon in hand uses up. */
	int32 AmmoOfFirstShot(const FPlayer& P);
	/** From a place in the middle of the player, at the height of the weapon. */
	void FireFirstWeapon(FStepContext& C, int32 Index, int32 X, int32 Y);
	/** Whether a player sees what is so many pixels wide to either side of a place, and high upwards and downwards. */
	bool IsInSight(const FStepContext& C, const FPlayer& P, int32 X, int32 Y, int32 Side, int32 End);
}
