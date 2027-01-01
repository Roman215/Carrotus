#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** One recorded sound, an effect or an instrument of a song, and how it is played unless something else is asked for. */
	struct FWave
	{
		std::vector<int8> Samples;
		/** The same as fine as a file of the player's has them; empty for the game's own. */
		std::vector<int16> Fine;
		/** Samples in a second; of an instrument, where its middle C is played. */
		uint32 Rate = 0;
		/** Up to 127. */
		uint8 Volume = 0;
		bool bLoops = false;
		uint32 LoopStart = 0;
		uint32 LoopEnd = 0;
	};

	/** What a file of sounds, SOUNDS.00n, says of one of them. */
	struct FStoredSound
	{
		std::string Name;
		std::size_t Start = 0;
		std::size_t Size = 0;
		/** It lies in SOUNDS.000 and not in the file that names it. */
		bool bInFirstFile = false;
	};

	/** The list at the end of a file of sounds. The samples lie before it as they are. */
	CARROTUSCORE_API TResult<std::vector<FStoredSound>> ReadSoundList(std::span<const uint8> Bytes);
}
