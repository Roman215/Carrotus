#include "Jazz2/Picture/HiddenTiles.h"

#include "Jazz2/Picture/LevelTiles.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Levels/HiddenWalls.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	FHiddenTiles::FHiddenTiles(const FPlayWorld& World) : Columns(World.TileColumns()), Rows(World.TileRows())
	{
		// Half of the original's largest view, the tile it shows only a part of, and how far one can look up and down.
		constexpr int32 TilesAside = 11;
		constexpr int32 TilesUpAndDown = 10;
		// It shows so much that a level's outer wall often ends just within it.
		constexpr int32 TilesAtRim = 4;
		const FLevelTiles Tiles(World);
		const FLevelLook Look = Tiles.Look();
		const FLevelMason Mason(Look);
		const FTileSet Places = Tiles.FindPlaces();
		const FHiddenWalls Hidden(Look, Mason, Places, Around(Tiles.Size(), Places, TilesAside, TilesUpAndDown),
			Around(Tiles.Size(), Places, TilesAside - TilesAtRim, TilesUpAndDown - TilesAtRim), true);
		std::ranges::transform(Hidden.Covers(), std::back_inserter(Covers), [&Tiles](const FCover& Cover) {
			return Cover.Kind == FCover::EKind::None ? NoCover : Cover.Kind == FCover::EKind::Block ? Tiles.WordOf(Cover.Number) : uint16{0};
		});
	}
}
