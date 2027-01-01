#include "Levels/TileGrid.h"

namespace Carrotus
{
	namespace
	{
		/** Along each line of tiles, all within so many of one that is there. */
		template <typename FPlaceOf>
		FTileSet SpreadAlong(const FTileSet& Tiles, std::size_t Count, int32 Lines, int32 Length, int32 Reach, FPlaceOf PlaceOf)
		{
			FTileSet All(Count);
			for (int32 Line = 0; Line < Lines; ++Line)
			{
				int32 Done = 0;
				for (int32 At = 0; At < Length; ++At)
				{
					if (Tiles.Has(PlaceOf(Line, At)))
					{
						const int32 End = std::min(At + Reach + 1, Length);
						for (Done = std::max(Done, At - Reach); Done < End; ++Done)
						{
							All.Add(PlaceOf(Line, Done));
						}
					}
				}
			}
			return All;
		}
	}

	FTileSet Around(const FTileGrid& Grid, const FTileSet& Tiles, int32 Aside, int32 UpAndDown)
	{
		const FTileSet Tall = SpreadAlong(Tiles, Grid.Count(), Grid.Columns, Grid.Rows, UpAndDown, [&Grid](int32 TileX, int32 TileY) { return Grid.PlaceOf(TileX, TileY); });
		return SpreadAlong(Tall, Grid.Count(), Grid.Rows, Grid.Columns, Aside, [&Grid](int32 TileY, int32 TileX) { return Grid.PlaceOf(TileX, TileY); });
	}
}
