#pragma once

#include "Presentation/Frame.h"
#include "Presentation/ThingsByKey.h"

#include <vector>

namespace Carrotus
{
	/** A rectangle of the display and what of the sheet it shows. */
	struct FFrameQuad
	{
		static constexpr int32 NoMask = -1;

		/** In pixels of the display. */
		FBox Box;
		/** How many pixels of the display one of the sheet's covers. */
		FPixelScale Scale;
		/** The sheet under the top left corner, in as many parts of its pixels as the scale has display pixels. */
		int32 U = 0;
		int32 V = 0;
		/** 0 where the same column goes all the way across, -1 where left and right are swapped. */
		int32 StepU = 1;
		int32 MaskU = NoMask;
		int32 MaskV = NoMask;
		/**
		 * What lies below is shown bent: the sheet tells how far to the right to look, the place of the mask how far below. The ink
		 * tells how many quarters of it are seen; with none it has a bubble's tint.
		 */
		bool bBends = false;
		/** As FFrameLayer::bIsLit. */
		bool bIsLit = false;
		FInk Ink;
	};

	/**
	 * Lays a frame out for a display: what lies between two steps is shown where it is by now, to the display's own pixel.
	 * Everything is whole numbers from here on, so a graphics card and a test come to the same picture.
	 */
	class FFrameLayout
	{
	public:
		/** A mirror at the top of a window shows what lies this many rows of the canvas above it. */
		static constexpr int32 RowsAboveMirror = 45;

		/** Alpha is how far the time is from Previous to Latest; without a Previous everything is where Latest has it. */
		CARROTUSCORE_API void LayOut(const FFrame& Latest, const FFrame* Previous, double Alpha, const FImageSheet& Sheet, FPixelScale Scale);

		const std::vector<FFrameQuad>& AllQuads() const { return Quads; }
		/** The quads from here on lie over the views' finished pictures. */
		std::size_t FrontFrom() const { return FirstInFront; }
		/** The views as they are now, their windows in pixels of the display. */
		const std::vector<FFrameView>& AllViews() const { return Views; }
		/** The parts of the display with a lit layer each, such as every player's own view: light stays in its own. */
		const std::vector<FBox>& AllLitWindows() const { return LitWindows; }
		/** The window of the view a quad lies in. */
		CARROTUSCORE_API FBox WindowAround(const FFrameQuad& Quad) const;

	private:
		/** Where a thing is now on the display, from the top left of its layer's window, or a layer's corner. */
		struct FPlaceNow
		{
			int32 X = 0;
			int32 Y = 0;
		};

		struct FLayerNow
		{
			FPlaceNow Corner;
			/** Its corner in the frame's own parts of a pixel. */
			double ExactX = 0;
			double ExactY = 0;
			FBox Window;
			/** The window with what a mirror needs above it. */
			FBox Reach;
			int32 WetFrom = FFrameLayer::Dry;
			FPixelScale Scale;
			bool bIsLit = false;
		};

		void FindLayers(const FFrame& Latest, const FFrame* Previous, double Alpha, FPixelScale Scale);
		void FindViews(const FFrame& Latest, const FFrame* Previous, double Alpha, FPixelScale Scale);
		void FindPlaces(const FFrame& Latest, const FFrame* Previous, double Alpha);
		void AddItem(const FFrameItem& Item, std::size_t Index, const FImageSheet& Sheet);
		void AddGlass(const FFrameItem& Item, const FBox& Box, const FBox& Shown, const FImageSheet& Sheet, FPixelScale Scale);
		void AddMirror(const FFrameItem& Item, const FBox& Box, const FBox& Shown, FPixelScale Scale);
		/** Keeps the last quad where it is inside a box, its lower part in wet colours. */
		void CutLast(const FBox& Box, int32 WetFrom);
		/** What an ink becomes when what it has put down is shown once more in another. */
		FInk Through(const FInk& Glass, FInk Ink) const;

		/** What only a mirror could see is not shown itself. */
		void CutAbove();

		std::vector<FFrameQuad> Quads;
		std::vector<FLayerNow> Layers;
		std::vector<FPlaceNow> Places;
		std::vector<FFrameView> Views;
		std::vector<FBox> LitWindows;
		std::vector<FWholeSet> WholeSets;
		std::size_t FirstInFront = 0;
		FThingsByKey ThingsBefore;
	};
}
