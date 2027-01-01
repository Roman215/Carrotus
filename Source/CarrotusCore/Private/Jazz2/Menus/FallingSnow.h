#pragma once

#include "Jazz2/Picture/DrawContext.h"
#include "Jazz2/Play/RandomNumbers.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** The snow before the pages of the Christmas edition: few flakes while it is calm, and more and more in a gust, which carries them along. */
	class FFallingSnow
	{
	public:
		/**
		 * Lets it snow for a picture more, over all that is drawn so far. FirstPicture is that of the flakes nearest; the original fills a screen
		 * UsualWidth wide, and a wider one gets as many more.
		 */
		void Step(const FDrawContext& C, int32 FirstPicture, int32 UsualWidth, int32 Milliseconds, FRandomNumbers& Luck);

	private:
		/** Places are from the middle of the screen, as many times larger as the flake is far away. They begin anew after the last number, as the original's do. */
		struct FFlake
		{
			int32 X = 0;
			int32 Y = 0;
			int32 Depth = 0;
			int32 Speed = 0;
			/** So many pictures smaller than others so far away. */
			int32 Smaller = 0;
			/** How much further to the right it is shown: those far away reach only across the usual width. */
			int32 Aside = 0;
		};

		static FFlake NewFlake(FRandomNumbers& Luck);
		static FFlake FromAbove(int32 Height, FRandomNumbers& Luck);
		void StepWind(FRandomNumbers& Luck);

		std::vector<FFlake> Flakes;
		/** How many of them fall on a screen of the usual width. */
		int32 Falling = 256;

		/** How far a gust is, from 1 on; 0 while it is calm. */
		int32 GustAt = 0;
		int32 GustSpeed = 0;
		struct FWind
		{
			int32 Across = 0;
			int32 Down = 0;
			int32 Away = 0;
		};
		FWind Strongest;
		FWind Now;
	};
}
