#pragma once

#include "Jazz1/Formats/Level.h"
#include "Levels/TileGrid.h"

namespace Carrotus::Jazz1
{
	inline constexpr FTileGrid LevelGrid{LevelColumns, LevelRows};

	/**
	 * The tiles somebody of a rabbit's size gets to: from the start and by warps, through ground that is open from one side and blocks that break.
	 * Caves cut off from there count too where the level has put things into them, for how they are reached is not to be seen in its grid.
	 */
	FTileSet FindPlaces(const FLevel& Level);
}
