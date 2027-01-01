#pragma once

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/Level.h"

#include <algorithm>
#include <vector>

namespace Carrotus::Jazz1
{
	/** What a wider view shows where the original's never came, behind a level's walls and below its last row. It is a matter of the picture alone. */
	class FHiddenGround
	{
	public:
		CARROTUSCORE_API FHiddenGround(const FLevel& Level, const FBlocks& Blocks);

		/** So far below its last row a level goes on for a view that shows more than it has. */
		static constexpr int32 RowsBelow = 6;

		/** What a wider view has at a place of the grid. */
		uint16 Shown(std::size_t Place, uint16 Word) const { return Covers[Place] == NoCover ? Word : Covers[Place]; }
		uint16 Below(int32 TileX, int32 Row) const { return Under[static_cast<std::size_t>(std::min(Row, RowsBelow - 1) * LevelColumns + TileX % LevelColumns)]; }
		bool Covered(std::size_t Place) const { return Covers[Place] != NoCover; }

	private:
		static constexpr uint16 NoCover = 0xffff;

		std::vector<uint16> Covers;
		std::vector<uint16> Under;
	};
}
