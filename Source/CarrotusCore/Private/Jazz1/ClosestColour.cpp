#include "ClosestColour.h"

#include <cstdlib>
#include <limits>

namespace Carrotus::Jazz1
{
	uint8 ClosestToShare(const FColourSet& Colours, const FColour& Colour, int32 Share)
	{
		uint8 Best = 0;
		int32 Least = std::numeric_limits<int32>::max();
		for (std::size_t Number = 0; Number < Colours.size(); ++Number)
		{
			int32 Distance = 0;
			for (std::size_t Part = 0; Part < Colour.size(); ++Part)
			{
				Distance += std::abs(Colours[Number][Part] - (Colour[Part] * Share >> 8));
			}
			if (Distance < Least)
			{
				Least = Distance;
				Best = static_cast<uint8>(Number);
			}
		}
		return Best;
	}
}
