#pragma once

#include "Jazz1/Play/Guest.h"

namespace Carrotus::Jazz1
{
	/** A portrait of so many rows, as wide as goes with it. Its outlines stay sharp: each pixel is one of those it stands for, and none is mixed. */
	FGuestPortrait MakeSmaller(const FGuestPortrait& Portrait, const FColourSet& Colours, int32 Rows);
}
