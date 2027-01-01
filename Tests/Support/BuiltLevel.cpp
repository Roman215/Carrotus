#include "Support/BuiltLevel.h"

namespace Carrotus::Tests::Built
{
	using namespace Jazz2;

	void AddLayer(FPlayWorld& World, int32 Index)
	{
		FLevelFile& Level = World.Level;
		const FLayer& Play = Level.Layers[PlayLayer];
		FLayer& Layer = Level.Layers[static_cast<std::size_t>(Index)];
		Layer.bHasTiles = true;
		Layer.Width = Layer.RepeatedWidth = Play.Width;
		Layer.Height = Play.Height;
		Layer.SpeedX = Layer.SpeedY = 0x10000;
		for (int32 Count = Layer.Width / 4 * Layer.Height; Count > 0; --Count)
		{
			Layer.Groups.push_back(static_cast<uint16>(Level.Groups.size()));
			Level.Groups.emplace_back();
		}
	}

	FPlayWorld MakeLevel(int32 Columns, int32 Rows)
	{
		FPlayWorld World;
		World.Level.Layers[PlayLayer].Width = Columns;
		World.Level.Layers[PlayLayer].Height = Rows;
		AddLayer(World, PlayLayer);
		World.Level.Events.resize(static_cast<std::size_t>(Columns * Rows));
		World.Tileset.Tiles.resize(3);
		World.Level.FirstAnimated = 3;
		World.Level.TileKinds.resize(3);
		World.Tileset.Tiles[Stone].Shown.fill(~0u);
		World.Tileset.Tiles[Stone].Solid.fill(~0u);
		World.Tileset.Tiles[Leaf].Shown.fill(0xffff);
		return World;
	}

	uint16& TileAt(FPlayWorld& World, int32 TileX, int32 TileY, int32 Index)
	{
		const FLayer& Layer = World.Level.Layers[static_cast<std::size_t>(Index)];
		const uint16 Group = Layer.Groups[static_cast<std::size_t>(TileY * Layer.GroupsAcross() + TileX / 4)];
		return World.Level.Groups[Group][static_cast<std::size_t>(TileX % 4)];
	}

	void Build(FPlayWorld& World, const FBox& Tiles, uint16 Tile, int32 Index)
	{
		for (int32 Cell = 0; Cell < Tiles.Width * Tiles.Height; ++Cell)
		{
			TileAt(World, Tiles.X + Cell % Tiles.Width, Tiles.Y + Cell / Tiles.Width, Index) = Tile;
		}
	}

	uint32& EventAt(FPlayWorld& World, int32 TileX, int32 TileY)
	{
		return World.Level.Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)];
	}
}
