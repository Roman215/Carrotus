#pragma once

#include "Jazz2/Shell/SavedLevel.h"

#include <string_view>

namespace Carrotus::Jazz2
{
	struct FOriginalSave
	{
		FSavedLevel Game;
		/** The place of its episode among all there were; that of a level by itself is beyond them. */
		int32 Episode = 0;
	};

	/**
	 * Reads a game saved by the original. The state of its level is kept as the program had it in memory, with places in its
	 * own code, so the game goes on at the beginning of that level, with what the players had.
	 */
	TResult<FOriginalSave> ReadOriginalSave(std::span<const uint8> Bytes, std::string_view Version);
}
