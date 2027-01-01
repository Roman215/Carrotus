#pragma once

#include "Editor/Drawing.h"
#include "Editor/Kit.h"
#include "Presentation/Frame.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace Carrotus::Editor
{
	class FUiPainter;

	/** The frame's sets of colours beside the editor's own, which come first. */
	namespace UiColours
	{
		inline constexpr uint8 Kit = 1;
		inline constexpr uint8 Sky = 2;
		/** Those of pictures, from here on. */
		inline constexpr uint8 Pictures = 3;
	}

	/** A kit's pictures on a sheet. */
	class FKitImages
	{
	public:
		/** The most of a level's map that is on the sheet; a larger level leaves tiles out. */
		static constexpr int32 MapWidth = 256;
		static constexpr int32 MapHeight = 96;

		FKitImages(FImageSheet& InSheet, const FKit& Kit);

		struct FImage
		{
			int32 Image = FFrameItem::None;
			FInk Ink;
		};
		const FImage& Tile(int32 Number) const { return Tiles[static_cast<std::size_t>(Number)]; }
		/** What is solid of it, in the number 1. */
		int32 Solid(int32 Number) const { return Solids[static_cast<std::size_t>(Number)]; }
		/** The picture of a kind of thing, which outlives this. It comes onto the sheet when it is first asked for. */
		const FImage& Thing(const FThingKind& Kind);
		/** The colours of things from other levels, behind those of the kit. */
		void ShowColours(FUiPainter& Painter) const;

		/** Paints the level as seen from far away. */
		void DrawMap(const FKit& Kit, const FDrawing& Drawing);
		int32 Map() const { return MapImage; }
		/** So many tiles of the level are one pixel of the map. */
		static int32 TilesPerPixel(const FTileLayer& Layer);

	private:
		uint8 SetOf(const std::shared_ptr<const FColourSet>& Colours);

		FImageSheet& Sheet;
		std::vector<FImage> Tiles;
		std::vector<int32> Solids;
		std::unordered_map<const FThingKind*, FImage> Things;
		std::vector<std::shared_ptr<const FColourSet>> OtherColours;
		/** The number that a tile comes closest to as a whole. */
		std::vector<uint8> FromAfar;
		int32 MapImage = FFrameItem::None;
	};
}
