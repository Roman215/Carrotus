#pragma once

#include "Episodes/LevelText.h"
#include "Jazz2/Formats/LevelFile.h"

namespace Carrotus::Episodes
{
	/** A level of the second game with nothing in it, but with the sky, the light and the music of the one it takes after. */
	CARROTUSCORE_API Jazz2::FLevelFile WithoutCells(const Jazz2::FLevelFile& Model);

	/** What a text says of a level, laid over what it begins with. Unread counts the cells that made no sense. */
	CARROTUSCORE_API Jazz2::FLevelFile LayOver(const FLevelText& Text, Jazz2::FLevelFile Beginning, int32& Unread);

	/** The other way: puts into a text what a level has otherwise than its beginning. */
	CARROTUSCORE_API void PutInto(FLevelText& Text, const Jazz2::FLevelFile& Level, const Jazz2::FLevelFile& Beginning);

	/** A layer's tiles one by one, row by row, in rows of whole groups. */
	CARROTUSCORE_API std::vector<uint32> TilesOf(const Jazz2::FLevelFile& Level, const Jazz2::FLayer& Layer);
	/** The other way for all layers at once: equal groups are shared, and the first is empty. */
	CARROTUSCORE_API void SetTiles(Jazz2::FLevelFile& Level, const std::array<std::vector<uint32>, Jazz2::LayerCount>& Tiles);
	/** How many cells a row of a layer is kept in: whole groups, and as often as it takes for a layer that goes on beside itself to meet its next copy at one. */
	CARROTUSCORE_API int32 CellsKept(int32 Width, bool bRepeats);
	/** What a layer had in the part that stays is still there; what is new is empty. The play layer's events go with it. */
	CARROTUSCORE_API void Resize(Jazz2::FLevelFile& Level, int32 Layer, int32 Width, int32 Height);
}
