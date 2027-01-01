#pragma once

#include "Foundation/Colour.h"

#include <vector>

namespace Carrotus
{
	/** A picture with colours of its own, row by row, made for pixels a fifth higher than wide. */
	struct FColouredPicture
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
		FColourSet Colours{};
	};
}
