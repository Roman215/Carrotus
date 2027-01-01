#pragma once

#include "Editor/LevelWork.h"
#include "Presentation/Box.h"

#include <vector>

namespace Carrotus::Editor
{
	struct FKit;

	/** Where a level of the first game begins is no event of it, but is put down like one here. */
	inline constexpr uint32 StartThing = 0x100;

	/** A block of a level that is put down at once. */
	struct FBrush
	{
		int32 Width = 1;
		int32 Height = 1;
		/** Row by row. */
		std::vector<uint32> Tiles{0};
		/** As many, for a block that was cut out of a level; none otherwise. */
		std::vector<uint32> Things;

		std::size_t PlaceOf(int32 X, int32 Y) const { return static_cast<std::size_t>(Y * Width + X); }
		/** With left and right swapped. */
		CARROTUSCORE_API FBrush Flipped(const FKit& Kit) const;
		/** What a level has in these cells of a layer, and where it is the one of play, the things in them. */
		CARROTUSCORE_API static FBrush Cut(const FDrawing& Drawing, std::size_t Layer, const FBox& Cells);
	};

	/** What stands in a cell; the start of a level is one of its things here. */
	CARROTUSCORE_API uint32 ThingIn(const FDrawing& Drawing, FCell At);
	/** Puts one down in place of whatever is there, or takes that away. A level has one start, which cannot be taken away but goes elsewhere. */
	CARROTUSCORE_API void PutThing(FLevelWork& Work, FCell At, uint32 Thing);

	/** Puts a brush down with its upper left corner in a cell. */
	CARROTUSCORE_API void Stamp(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, FCell At);
	/** Covers cells with it again and again, from the first of them on. */
	CARROTUSCORE_API void Cover(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, const FBox& Cells);
	/** Covers all cells that have the same tile as this one and hang together with it. */
	CARROTUSCORE_API void Pour(FLevelWork& Work, std::size_t Layer, const FBrush& Brush, FCell At);
	/** Takes the tiles, or what stands in them, out of cells. */
	CARROTUSCORE_API void Clear(FLevelWork& Work, std::size_t Layer, const FBox& Cells, uint32 Air, bool bTiles, bool bThings);

	/** The cells on the way from one to another, both among them. */
	CARROTUSCORE_API std::vector<FCell> CellsBetween(FCell From, FCell To);
	/** The cells that two of them are the corners of. */
	CARROTUSCORE_API FBox CellsFromTo(FCell From, FCell To);
}
