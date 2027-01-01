#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus
{
	/** Red, green and blue. */
	using FColour = std::array<uint8, 3>;
	using FColourSet = std::array<FColour, 256>;
}
