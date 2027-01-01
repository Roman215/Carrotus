#pragma once

#include "Editor/Kit.h"
#include "Foundation/Result.h"
#include "Jazz2/Formats/LevelFile.h"

namespace Carrotus::Jazz2
{
	struct FGameFiles;
}

namespace Carrotus::Editor
{
	/** Every thing there is, with no pictures yet. */
	std::vector<FThingKind> ReadThings(const Jazz2::FGameFiles& Stock);
	/** The kit of a level of the second game: all its tileset has, and every thing there is. */
	TResult<FKit> MakeKit(const Jazz2::FGameFiles& Stock, const Jazz2::FLevelFile& Level);
}
