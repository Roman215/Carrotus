#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Jazz2
{
	struct FPlayWorld;

	/** What a view that shows more than the original's has where that never came: behind a level's walls more wall, and not their bare backs. */
	class FHiddenTiles
	{
	public:
		CARROTUSCORE_API explicit FHiddenTiles(const FPlayWorld& World);

		/** What such a view has in a cell of the layer things live in. */
		uint16 Shown(int32 TileX, int32 TileY, uint16 Word) const
		{
			const uint16 Cover = TileX < Columns ? Covers[static_cast<std::size_t>(TileX) * static_cast<std::size_t>(Rows) + static_cast<std::size_t>(TileY)] : NoCover;
			return Cover == NoCover ? Word : Cover;
		}

	private:
		static constexpr uint16 NoCover = 0xffff;

		int32 Columns;
		int32 Rows;
		std::vector<uint16> Covers;
	};
}
