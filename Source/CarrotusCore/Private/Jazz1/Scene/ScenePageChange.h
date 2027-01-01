#pragma once

#include "Foundation/Colour.h"

#include <span>

namespace Carrotus::Jazz1
{
	/** How the pages of a scene come and go: the colours of a fade, and a circle that opens. */
	namespace ScenePageChange
	{
		inline constexpr int32 FadeSteps = 16;
		/** Circles drawn in one picture, and the pictures until all of the screen is open. */
		inline constexpr int32 CirclesAtOnce = 3;
		inline constexpr int32 CircleSteps = 74;

		/** The colours at a step of a fade that comes in, 0 being black. The last step falls a little short of them. */
		FColourSet Faded(const FColourSet& Colours, int32 Step);
		/** Takes the pixels on a circle around the screen's middle over from the page. */
		void OpenCircle(std::span<const uint8> Page, std::span<uint8> Screen, int32 Radius);
	}
}
