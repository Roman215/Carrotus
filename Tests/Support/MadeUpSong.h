#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Tests
{
	/**
	 * A song file of random notes and effects, some of which none of the game's own songs uses. The oracle makes the same from the
	 * same seed.
	 */
	std::vector<uint8> MakeUpSong(uint32 Seed);
}
