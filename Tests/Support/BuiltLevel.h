#pragma once

#include "Jazz2/Play/PlayWorld.h"
#include "Presentation/Frame.h"

/** Levels of the second game that a test builds itself. */
namespace Carrotus::Tests::Built
{
	inline constexpr uint16 Nothing = 0;
	/** Painted all over, and solid. */
	inline constexpr uint16 Stone = 1;
	/** Half painted, and stops nobody. */
	inline constexpr uint16 Leaf = 2;
	inline constexpr uint32 Start = 0x1d;

	/** A level without anything in it whose tiles are these. */
	Jazz2::FPlayWorld MakeLevel(int32 Columns, int32 Rows);
	/** Another of its layers, as large as the one things live in and right before or behind it, with nothing in it either. */
	void AddLayer(Jazz2::FPlayWorld& World, int32 Index);

	uint16& TileAt(Jazz2::FPlayWorld& World, int32 TileX, int32 TileY, int32 Index = Jazz2::PlayLayer);
	void Build(Jazz2::FPlayWorld& World, const FBox& Tiles, uint16 Tile, int32 Index = Jazz2::PlayLayer);
	uint32& EventAt(Jazz2::FPlayWorld& World, int32 TileX, int32 TileY);
}
