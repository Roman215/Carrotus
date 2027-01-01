#pragma once

#include "Foundation/Colour.h"

namespace Carrotus::Jazz1
{
	/** The number of the colour that comes closest to a share of Colour, counted in 256ths; the first of those that are equally close. */
	uint8 ClosestToShare(const FColourSet& Colours, const FColour& Colour, int32 Share);
}
