#pragma once

#include "Jazz2/Sound/Module.h"
#include "Sound/OtherSong.h"

#include <memory>

namespace Carrotus::Jazz2
{
	/** The Amiga's own tuning, by which the game's tables were made: for whoever has not the game to read them from. */
	CARROTUSCORE_API FAmigaTuning UsualAmigaTuning();

	/** A module for a game that does not know them, as it sounds here. */
	CARROTUSCORE_API std::shared_ptr<const Sound::IOtherSong> SongOf(FModule Module);
}
