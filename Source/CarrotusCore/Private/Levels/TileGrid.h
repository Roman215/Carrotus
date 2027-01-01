#pragma once

#include "Foundation/Bits.h"

#include <array>
#include <limits>

namespace Carrotus
{
	namespace ESide
	{
		enum : std::size_t
		{
			Left,
			Right,
			Above,
			Below
		};
	}

	inline std::size_t OtherSideOf(std::size_t Side) { return Side ^ 1; }

	/** How large a level is in tiles, and the places of those, counted down one column after another. */
	struct FTileGrid
	{
		static constexpr std::size_t NoPlace = std::numeric_limits<std::size_t>::max();

		int32 Columns = 0;
		int32 Rows = 0;

		std::size_t Count() const { return static_cast<std::size_t>(Columns) * static_cast<std::size_t>(Rows); }
		std::size_t PlaceOf(int32 TileX, int32 TileY) const { return static_cast<std::size_t>(TileX) * static_cast<std::size_t>(Rows) + static_cast<std::size_t>(TileY); }
		int32 ColumnOf(std::size_t Place) const { return static_cast<int32>(Place / static_cast<std::size_t>(Rows)); }
		int32 RowOf(std::size_t Place) const { return static_cast<int32>(Place % static_cast<std::size_t>(Rows)); }

		/** The places beside one in the order of ESide, none beyond the level's ends. */
		std::array<std::size_t, 4> SidesOf(std::size_t Place) const
		{
			const std::size_t Next = static_cast<std::size_t>(Rows);
			return {Place >= Next ? Place - Next : NoPlace, Place + Next < Count() ? Place + Next : NoPlace, Place % Next != 0 ? Place - 1 : NoPlace,
				Place % Next != Next - 1 ? Place + 1 : NoPlace};
		}
	};

	/** Some of a level's tiles, by their places. */
	using FTileSet = FBits;

	/** All that lies so many tiles or fewer to the side of one of them, and so many above or below. */
	FTileSet Around(const FTileGrid& Grid, const FTileSet& Tiles, int32 Aside, int32 UpAndDown);
}
