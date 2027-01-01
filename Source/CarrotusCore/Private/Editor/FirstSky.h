#pragma once

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/Level.h"

namespace Carrotus::Editor
{
	/** The colour behind each 256th of a level's height, as the original has it where that is in the middle of its view. */
	FColourSet SkyOf(const Jazz1::FLevel& Level, const Jazz1::FBlocks& Blocks);
}
