#pragma once

#include "Foundation/Colour.h"

#include <span>
#include <vector>

namespace Carrotus
{
	/** A picture made of a few colours, a number for each pixel. */
	struct FFewerColours
	{
		std::vector<uint8> Numbers;
		std::vector<FColour> Colours;
	};

	/** The picture in no more than Most colours, from 1 to 256: those that lie nearest to each other become one. */
	FFewerColours WithFewerColours(std::span<const FColour> Pixels, std::size_t Most);
}
