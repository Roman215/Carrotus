#pragma once

#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"
#include "Presentation/ScreenFit.h"

namespace Carrotus::Jazz1
{
	/** The rows of the original's screen that its panel takes. */
	inline constexpr int32 PanelRows = PictureHeight - PlayHeight;

	/** The rows of a level that are seen: those above the panel, or all where there is none. */
	CARROTUSCORE_API int32 RowsOfLevel(const FPlayFit& Fit, bool bHasPanel = true);

	/** Where what stood still on the original's screen lies over a level that is seen wider, or from further away. */
	struct FHudPlace
	{
		/** The size of its pixels. The boxes are in pixels of the level's picture where that is the frame's, in those of the display otherwise. */
		FPixelScale Scale = FFrameLayer::OfFrame;
		/** All that can be seen, the original's screen above the panel, and the panel, which has no height where there is none. */
		FBox Whole;
		FBox Screen;
		FBox Panel;

		FPixelScale Pixel() const { return Scale == FFrameLayer::OfFrame ? FPixelScale{} : Scale; }
	};

	FHudPlace PlaceHud(const FPlayFit& Fit, const FPlayWorld& World, bool bHasPanel);
}
