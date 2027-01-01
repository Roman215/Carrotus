#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** The way the view should go this step: after the player, or to the end sign. */
	void AimCamera(FPlayContext& C);
	/** Moves the view, pixel by pixel as far as the level reaches. */
	void ScrollCamera(FPlayContext& C);
	/** The view of who is out shows what somebody else sees who still plays. */
	void WatchAnother(FPlayContext& C);
}
