#pragma once

#include "Foundation/Colour.h"

#include <span>
#include <vector>

namespace Carrotus::Editor
{
	/** A picture in no more colours than it needs. */
	struct FFewColours
	{
		std::vector<FColour> Colours;
		/** For each pixel its colour's number. */
		std::vector<uint8> Numbers;
	};

	/** The colours, 256 at the most, that come closest to all of a picture's. */
	CARROTUSCORE_API FFewColours InFewColours(std::span<const FColour> Pixels, std::size_t Most);
}
