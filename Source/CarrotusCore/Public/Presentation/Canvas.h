#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus
{
	/** A picture drawn pixel by pixel: colour numbers, row by row. */
	struct FCanvas
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Numbers;

		void SetSize(int32 InWidth, int32 InHeight)
		{
			Width = InWidth;
			Height = InHeight;
			Numbers.resize(static_cast<std::size_t>(Width) * static_cast<std::size_t>(Height));
		}
	};
}
