#pragma once

#include "Jazz1/Formats/Song.h"

namespace Carrotus::Jazz1
{
	/** Reads the part of a song that says what is played after what, once its patterns are there; false if it is damaged. */
	bool ReadSongOrder(std::span<const uint8> Part, FSong& Song);
}
