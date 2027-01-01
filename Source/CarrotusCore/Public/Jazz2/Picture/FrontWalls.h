#pragma once

#include "Foundation/Bits.h"
#include "Jazz2/Formats/LevelFile.h"

#include <array>

namespace Carrotus::Jazz2
{
	struct FPlayWorld;

	/**
	 * Walls that one can walk behind: tiles painted all over that stand before the ones things live among, where a rabbit gets to, and what
	 * is painted around them. The pipes one is shot through are none.
	 */
	class FFrontWalls
	{
	public:
		CARROTUSCORE_API explicit FFrontWalls(const FPlayWorld& World);

		/** Whether a cell of a layer of the level is part of one. */
		bool Has(int32 Layer, int32 CellX, int32 CellY) const
		{
			return CellX < Columns && CellY < Rows && Walls[static_cast<std::size_t>(Layer)].Has(static_cast<std::size_t>(CellX) * static_cast<std::size_t>(Rows) + static_cast<std::size_t>(CellY));
		}

	private:
		int32 Columns;
		int32 Rows;
		/** Column by column. Only layers that go with the view have any. */
		std::array<FBits, LayerCount> Walls;
	};
}
