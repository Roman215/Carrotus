#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Tests
{
	/**
	 * A file of the second game's music with random notes, effects and instruments that move by themselves, which none of the
	 * game's own do. The oracle's digests were made of the same ones.
	 */
	std::vector<uint8> MakeUpModule(uint32 Seed);
}
