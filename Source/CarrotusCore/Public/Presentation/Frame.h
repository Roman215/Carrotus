#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Types.h"
#include "Presentation/FrameView.h"
#include "Presentation/ImageSheet.h"

#include <limits>
#include <vector>

namespace Carrotus
{
	/** How many pixels of the display a pixel of the canvas covers. */
	struct FPixelScale
	{
		int32 X = 1;
		int32 Y = 1;

		friend bool operator==(const FPixelScale&, const FPixelScale&) = default;
	};

	/** How colour numbers are put down: which of them let what is below show, and what the others turn into. */
	struct FInk
	{
		/** The numbers from the first to the last of these are clear; none is where the first is the greater. */
		uint8 ClearFrom = 1;
		uint8 ClearTo = 0;
		/** A number that shows becomes Number & Keep | Set. */
		uint8 Keep = 0xff;
		uint8 Set = 0;
		/** Which of the frame's colour sets it is looked up in. */
		uint8 Colours = 0;
		/** How many quarters of its colour are put down, and how many of what is below stay. */
		uint8 Own = AllQuarters;
		uint8 Below = 0;
		/** How many quarters of its colour glow around it, for a player who wants that. */
		uint8 Shines = 0;

		static constexpr uint8 AllQuarters = 4;

		static constexpr FInk Clearing(uint8 Number) { return {Number, Number, 0xff, 0}; }
		static constexpr FInk Solid(uint8 Number) { return {1, 0, 0, Number}; }

		constexpr bool IsClear(uint8 Number) const { return Number >= ClearFrom && Number <= ClearTo; }
		constexpr uint8 Of(uint8 Number) const { return static_cast<uint8>((Number & Keep) | Set); }

		friend bool operator==(const FInk&, const FInk&) = default;
	};

	/** What an item slides over when the camera moves: a depth of the level, or the screen itself, which never moves. */
	struct FFrameLayer
	{
		static constexpr int32 Dry = std::numeric_limits<int32>::max();
		static constexpr int32 None = -1;
		static constexpr FPixelScale OfFrame{0, 0};

		/** What of the layer lies at the top left of its window, and the window on the canvas. */
		int32 X = 0;
		int32 Y = 0;
		FBox Window;
		/** From this row of the layer down everything takes the colours of the water, which are the upper half. */
		int32 WetFrom = Dry;
		/** For what is drawn over a level in pixels of another size: how large they are. Its window is counted in pixels of the display then. */
		FPixelScale Scale = OfFrame;
		/** A layer before this one whose water covers it too, from the same line of the display on. */
		int32 WaterOf = None;
		/** As near as what shines, which lights it up for a player who wants that. */
		bool bIsLit = false;

		constexpr bool HasOwnScale() const { return Scale != OfFrame; }
	};

	enum class EFrameItem : uint8
	{
		/** An image, or the part of it that Source tells. */
		Image,
		/** An image one pixel wide drawn across the whole window. */
		Strip,
		/** A box in one colour. */
		Fill,
		/** Everything drawn so far, once more in this ink, where the box is. */
		Glass,
		/** What was drawn so far above the box's top, upside down in the box and three times as low. */
		Mirror,
		/**
		 * What was drawn so far, bent and tinted as by a bubble. The image tells how: its left half how far to the right of
		 * each pixel to look, its right half how far below it, both counted from FFrameItem::BubbleCentre; 0 leaves the pixel alone.
		 */
		Bubble,
		/** The same without the tint, and half as bright. */
		Pane,
	};

	/** One thing a frame draws, over all the items before it. Places are pixels of the item's layer. */
	struct FFrameItem
	{
		static constexpr int32 None = -1;
		static constexpr int32 BubbleCentre = 128;

		EFrameItem Kind = EFrameItem::Image;
		uint8 Layer = 0;
		/** An image with left and right swapped. */
		bool bMirrored = false;
		/** Between two pixels its way from the layer's corner is what is cut to the lesser one, not its place in the layer. */
		bool bFromCorner = false;
		FInk Ink;
		/** What moves carries the same key from step to step, so that it can be shown on its way; 0 stands where it is. */
		uint32 Key = 0;
		/** The place that moves, and where the item's corner lies from it. */
		int32 X = 0;
		int32 Y = 0;
		int32 OffsetX = 0;
		int32 OffsetY = 0;
		int32 Image = None;
		/** The part of the image that is shown, all of it when empty; the size of an item without one. */
		FBox Source;
		/** Shown only inside a box that moves with another item: that item, and the box from the place that moves. */
		int32 CutBy = None;
		FBox Cut;
		/** An image over the item's box: only where its numbers are in the upper half is the item shown. */
		int32 Mask = None;

		/** Shows nothing from now on. It stays among the others, some of which may be cut by it or by one after it. */
		void Hide()
		{
			Kind = EFrameItem::Fill;
			Image = None;
			Source = {};
		}
	};

	/** A colour set that needs all its numbers, with those that stand for it. Of any other the upper half has the colours of the water. */
	struct FWholeSet
	{
		uint8 Dry = 0;
		/** Under water, at the same numbers; no other where there is no water. */
		uint8 Wet = 0;
		/** For glass that leaves nothing of a number but its shade, which is one of the level's then. */
		uint8 InGlass = 0;
	};

	/** What a screen shows after a step. */
	struct FFrame
	{
		int32 Width = 320;
		int32 Height = 200;
		/** Places of layers and items are given in so many parts of a pixel; between two whole ones a thing is at the lesser. */
		int32 PartsOfPixel = 1;
		std::vector<FFrameLayer> Layers;
		std::vector<FFrameItem> Items;
		std::vector<FFrameView> Views;
		/** The items from here on lie over the views' finished pictures. */
		std::size_t FrontFrom = 0;
		/** There is always one, which inks use unless they say otherwise. */
		std::vector<FColourSet> Colours{FColourSet{}};
		std::vector<FWholeSet> WholeSets;

		void Clear()
		{
			Layers.clear();
			Items.clear();
			Views.clear();
			FrontFrom = 0;
		}
	};
}
