#pragma once

#include "Episodes/LevelText.h"
#include "Jazz1/Formats/Level.h"

#include <map>

namespace Carrotus::Episodes
{
	/** Where the water of a level without any stands, far below its last row. */
	inline constexpr int16 DryLevel = 9999;

	/** What a level has most of that one can walk through: the sky, or the wall behind everything in a world below ground. */
	uint16 AirOf(const Jazz1::FLevel& Level);

	/** A level of the first game with nothing in it, but with the looks, the music and the things of the one it takes after. */
	CARROTUSCORE_API Jazz1::FLevel WithoutCells(const Jazz1::FLevel& Model);

	/** Tiles with something that was brought from another level, counted row by row, and what that is: the level itself has nothing there. */
	using FBroughtCells = std::map<std::size_t, uint32>;

	/** What a text says of a level, laid over what it begins with. Unread counts the cells that made no sense. */
	CARROTUSCORE_API Jazz1::FLevel LayOver(const FLevelText& Text, Jazz1::FLevel Beginning, int32& Unread, FBroughtCells* Brought = nullptr);

	/** The other way: puts into a text what a level has otherwise than its beginning. */
	CARROTUSCORE_API void PutInto(FLevelText& Text, const Jazz1::FLevel& Level, const Jazz1::FLevel& Beginning, const FBroughtCells& Brought = {});

	/** Counts what its sums are over: enemies by difficulty, and items. */
	CARROTUSCORE_API void CountThings(Jazz1::FLevel& Level);
}
