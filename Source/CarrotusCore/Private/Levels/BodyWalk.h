#pragma once

#include "Levels/TileGrid.h"

#include <array>
#include <functional>
#include <vector>

namespace Carrotus
{
	/** Where somebody of a crouching rabbit's size can be in a level, however they get up or down there. What has been walked is not walked again. */
	class FBodyWalk
	{
	public:
		static constexpr int32 CellsPerTile = 8;
		static constexpr int32 PixelsPerCell = 4;
		/** The solid cells of a tile, a row a number, its lowest bit at the left. */
		using FSolidCells = std::array<uint8, CellsPerTile>;

		FBodyWalk(const FTileGrid& InGrid, const std::function<FSolidCells(std::size_t Place)>& SolidAt);

		/** Walks from some cells to wherever one can go, and says over which tiles. */
		FTileSet From(int32 Column, int32 Row, int32 Columns, int32 Rows);
		/** What is cut off from all that was walked, but where the level's makers put enough for it to be a place and not an emptiness with some leftovers. */
		FTileSet PlacesWith(const FTileSet& Things);

	private:
		/** Free cells side by side. */
		struct FRun
		{
			int32 Row = 0;
			int32 First = 0;
			int32 Last = 0;
		};

		/** Whether a body fits into a tile from one of its cells on, and nobody was there yet. */
		bool IsAnyFree(int32 Column, int32 Row);
		/** Goes to all of a row that is free between two cells, and to what hangs together with it. */
		void ReachRuns(int32 Row, int32 From, int32 To, FTileSet& Tiles);

		FTileGrid Grid;
		int32 CellColumns;
		int32 CellRows;
		/** By the upper left cell of a body. */
		std::vector<FBits> Blocked;
		std::vector<FRun> Ahead;
	};
}
