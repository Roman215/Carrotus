#pragma once

#include "Jazz2/Formats/LevelFile.h"
#include "Levels/BodyWalk.h"
#include "Levels/LevelMason.h"

#include <vector>

namespace Carrotus::Jazz2
{
	struct FPlayWorld;

	/** The layer things live in by its tiles as the level begins, each with a number of its own: a word that is met anywhere, flipped or not. */
	class FLevelTiles
	{
	public:
		explicit FLevelTiles(const FPlayWorld& InWorld);

		const FTileGrid& Size() const { return Grid; }
		uint16 WordOf(std::size_t Number) const { return Met[Number]; }
		FLevelLook Look() const;
		/** How a tile looks that a layer has somewhere, by its word. */
		FBlockLook LookAt(uint16 Word) const;
		/** The ground of a tile; a cell of it counts where more than half of it is solid, and what one can break or fall through does not. */
		FBodyWalk::FSolidCells SolidAt(std::size_t Place) const;
		int32 EventAt(std::size_t Place) const;
		/** The tiles a rabbit gets to: from where one begins and warps lead, and all that is cut off from there but has something in it. */
		FTileSet FindPlaces() const;

	private:
		uint16 NumberOf(uint16 Word) const;

		const FPlayWorld& World;
		FTileGrid Grid;
		/** By place, and each that there is once, in order. */
		std::vector<uint16> Words;
		std::vector<uint16> Met;
	};

	/** What a cell of a layer has, with nothing but the tile's number and which way it looks. */
	uint16 TileWordIn(const FLevelFile& Level, const FLayer& Layer, int32 CellX, int32 CellY);
}
