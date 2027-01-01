#pragma once

#include "Presentation/FrameLayout.h"

#include <vector>

namespace Carrotus
{
	/** A picture drawn without a graphics card, as colour numbers row by row: for tests and for pictures of the running game. */
	struct FRaster
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Numbers;
	};

	/** Draws laid-out quads one over the other, on number 0. */
	CARROTUSCORE_API void DrawQuads(const std::vector<FFrameQuad>& Quads, const FImageSheet& Sheet, FRaster& Raster);

	/** The same in colours, in which quads may be seen through and views are lit: what a graphics card shows. */
	template <typename TPixel>
	struct TColourRaster
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<TPixel> Pixels;
	};
	using FColourRaster = TColourRaster<FColour>;
	/** Red, green and blue in 5, 6 and 5 bits, and what is calculated with them cut off as it was on the machines of the time. */
	using FHighColourRaster = TColourRaster<uint16>;

	/** Draws a whole laid-out frame on black. The raster takes the frame's size. */
	CARROTUSCORE_API void DrawFrame(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale Scale, FColourRaster& Raster);
	CARROTUSCORE_API void DrawFrame(const FFrameLayout& Layout, const FFrame& Frame, const FImageSheet& Sheet, FPixelScale Scale, FHighColourRaster& Raster);
}
