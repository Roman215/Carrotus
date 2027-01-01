#pragma once

#include "Jazz2/Picture/ViewContext.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The sky of a level whose ground reaches to the horizon, with its stars. */
	class FSkyPicture
	{
	public:
		/** Takes the place of all that the view has so far, which lies behind it. */
		void Draw(const FViewContext& C, const FLayer& Layer, std::size_t FirstOfView);

	private:
		struct FStar
		{
			int16 X = 0;
			int16 Y = 0;
			/** How fast it goes with the view, 65536 being as fast. */
			int16 RateX = 0;
			int16 RateY = 0;
			uint8 Bright = 0;
		};

		void Deal(const FViewContext& C);
		void AddStars(const FViewContext& C) const;

		std::vector<FStar> Stars;
		/** The view's size, and its rows beside a panel. */
		std::array<int32, 3> DealtFor{};
	};
}
