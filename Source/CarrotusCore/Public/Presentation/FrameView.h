#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Types.h"
#include "Presentation/Box.h"

#include <array>
#include <vector>

namespace Carrotus
{
	/** A picture that lies flat below the view and above it, as far as the horizon in the view's middle. */
	struct FFrameGround
	{
		static constexpr int32 Side = 256;
		static constexpr int32 None = -1;

		int32 Image = None;
		/** What of it lies under the middle of the view, in 65536ths of its pixels. */
		int32 U = 0;
		int32 V = 0;
		/** What it fades to at the horizon. */
		FColour Far{};
		/** How much it sways, up to 128. */
		int32 Sway = 0;
		/** So many of the view's rows lie below those that the horizon is in the middle of. */
		int32 Below = 0;
	};

	/** A picture that stands behind all of a view, turned about its middle and repeated without an end. */
	struct FFrameBackdrop
	{
		static constexpr int32 Side = 128;
		static constexpr int32 None = -1;

		int32 Image = None;
		/** How far a pixel to the right in the view leads to the right and down in the picture, in 65536ths of its pixels. */
		int32 StepU = 0;
		int32 StepV = 0;
	};

	/** Ground made of tiles by a map, seen from above it as far as the horizon. Unlike all else it is looked up for each pixel of the display. */
	struct FFrameFloor
	{
		static constexpr int32 None = -1;
		static constexpr int32 TileSize = 32;
		/** So many tiles to both sides; beyond them it begins again. */
		static constexpr int32 MapSize = 256;

		/** An image of the tiles' numbers, and one of the tiles side by side: two, four, eight and so on. */
		int32 Map = None;
		int32 Tiles = None;
		/** It is seen from this row of the view on down, and would be endlessly far away at the horizon. */
		int32 FirstRow = 0;
		double Horizon = 0;
		/** A place on the ground, in its pixels, and the column and row of the view where that is seen. */
		double X = 0;
		double Y = 0;
		double Column = 0;
		double Row = 0;
		/** How far a row up leads ahead there and a column to the right aside, times the rows that a place is below the horizon. */
		double AheadX = 0;
		double AheadY = 0;
		double AsideX = 0;
		double AsideY = 0;
		/** Only so much of it is known around that place, and shown again beyond. */
		int32 Known = MapSize * TileSize;
		/** So many columns of the view in a row show the same. */
		int32 Every = 1;
		/** Where a shadow lies on it, which leaves only the first of its colours: its middle on the view, and how far it goes to all sides. */
		double ShadowX = 0;
		double ShadowY = 0;
		double ShadowAcross = 0;
		double ShadowDown = 0;

		/** The place on the ground that a column and row of the view show in their middle. */
		CARROTUSCORE_API std::array<double, 2> PlaceAt(double AtColumn, double AtRow) const;
		bool IsInShadow(double AtColumn, double AtRow) const
		{
			const double Across = (AtColumn - ShadowX) / ShadowAcross;
			const double Down = (AtRow - ShadowY) / ShadowDown;
			return ShadowAcross > 0 && Across * Across + Down * Down <= 1;
		}
	};

	/** Water that stands before all of a view from a row on down. */
	struct FFrameWater
	{
		static constexpr int32 GlintCount = 64;
		/** So many rows below its surface it is lighter. */
		static constexpr int32 LightRows = 16;

		bool bShown = false;
		/** The layer it stands in, and its first row there; when laid out, from the top of the view, above it when below 0. */
		uint8 Layer = 0;
		int32 Surface = 0;
		int32 Steps = 0;
		/** Where the view stands, in whole pixels, when laid out. */
		int32 ViewX = 0;
		/** The set whose first colours it glints in. */
		uint8 Colours = 0;
	};

	/** How bright a view is at the corners of its cells, and in between by how near they are. */
	struct FFrameLight
	{
		static constexpr int32 CellSize = 8;
		/** A picture is as it was drawn at this; it is black at 0 and turns white above. */
		static constexpr uint8 Full = 64;
		static constexpr uint8 Most = 127;

		/** Row by row, Across to a row; none where all of the view is fully lit. */
		std::vector<uint8> Corners;
		int32 Across = 0;
	};

	/** A part of the canvas in which a level is seen: what lies behind all that is drawn in it, and what its picture goes through when it is whole. */
	struct FFrameView
	{
		FBox Window;
		FFrameGround Ground;
		FFrameWater Water;
		FFrameLight Light;
		FFrameBackdrop Backdrop;
		FFrameFloor Floor;
	};

	/** A row of a view's ground. Every pixel shows a place Step further on in the row V of the picture, Fade of 63 of its colour. */
	struct FGroundRow
	{
		int32 U = 0;
		int32 V = 0;
		int32 Step = 0;
		int32 Fade = 0;
	};
	/** For a view of so many pixels. */
	CARROTUSCORE_API std::vector<FGroundRow> FindGroundRows(const FFrameGround& Ground, int32 Width, int32 Height);

	/** A row of water: from which places of the wave on it is moved to the side, four further every four pixels, and down, one further. */
	struct FWaterRow
	{
		uint8 Aside = 0;
		uint8 Down = 0;
	};
	CARROTUSCORE_API std::vector<FWaterRow> FindWaterRows(const FFrameWater& Water, int32 Surface, int32 Height);
	/** The wave: 256 times the pixels that water moves what is behind it. */
	CARROTUSCORE_API const std::array<int32, 256>& WaterWave();
}
