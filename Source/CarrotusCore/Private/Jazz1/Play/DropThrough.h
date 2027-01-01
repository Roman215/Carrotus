#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** With the keys to crouch and to jump the player leaves what they stand on downwards, where that can be jumped through and there is room below. */
	void DropThrough(FPlayContext& C);
	/** The drop lasts for as long as the player is within what they drop through. */
	void StepDrop(FPlayContext& C);
	/** Something would carry the player but for their drop, which goes on for that long. */
	bool IsDroppedThrough(FPlayer& Player);
}
