#pragma once

#include "Foundation/Colour.h"

#include <algorithm>

namespace Carrotus::Editor
{
	/** The number of the colour that comes closest to another. */
	inline uint8 NearestColour(const FColourSet& Colours, const FColour& Colour)
	{
		const auto Away = [&Colour](const FColour& Each)
		{
			int32 Sum = 0;
			for (std::size_t Part = 0; Part < Each.size(); ++Part)
			{
				const int32 Apart = Each[Part] - Colour[Part];
				Sum += Apart * Apart;
			}
			return Sum;
		};
		return static_cast<uint8>(std::ranges::min_element(Colours, {}, Away) - Colours.begin());
	}
}
