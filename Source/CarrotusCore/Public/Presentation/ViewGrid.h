#pragma once

#include "Foundation/Types.h"

namespace Carrotus
{
	/** How many views stand side by side on a screen, and how many rows of them there are. */
	struct FViewGrid
	{
		int32 Across = 1;
		int32 Down = 1;

		/** For so many players on a screen of a size: side by side where it is wide enough that nobody's view is taller than wide. */
		static constexpr FViewGrid For(int32 Players, int32 Width, int32 Height)
		{
			if (Players < 2)
			{
				return {};
			}
			if (Players < 4 && Width >= Players * Height)
			{
				return {Players, 1};
			}
			return Players == 2 ? FViewGrid{1, 2} : FViewGrid{2, 2};
		}

		friend bool operator==(const FViewGrid&, const FViewGrid&) = default;
	};
}
