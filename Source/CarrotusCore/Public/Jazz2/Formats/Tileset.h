#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A tile's side in pixels. */
	inline constexpr int32 TileSize = 32;
	/** As many tiles as a level can name, animated ones among them; older files have room for fewer. */
	inline constexpr int32 TileNumbers = 4096;
	inline constexpr int32 OldTileNumbers = 1024;

	struct FTile
	{
		/** A bit per pixel, the lowest at the left. */
		using FBits = std::array<uint32, TileSize>;

		std::array<uint8, TileSize * TileSize> Pixels{};
		/** What is drawn. A pixel's colour does not tell it: some tiles draw colour 0, some leave out others. */
		FBits Shown{};
		FBits Solid{};
	};

	struct FTileset
	{
		std::string Name;
		FColourSet Colours{};
		std::vector<FTile> Tiles;
		uint32 Checksum = 0;
	};

	CARROTUSCORE_API TResult<FTileset> ReadTileset(std::span<const uint8> Bytes);

	/** The tile with left and right swapped. */
	CARROTUSCORE_API FTile Flipped(const FTile& Tile);
}
