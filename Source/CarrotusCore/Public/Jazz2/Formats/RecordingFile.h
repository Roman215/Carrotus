#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Play/PlayerState.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A level as somebody has played it: what the menus show while nobody touches them. */
	struct FRecording
	{
		std::string Level;
		int32 Difficulty = 1;
		EGameMode Mode = EGameMode::Single;
		std::vector<int32> Characters;
		/** What was held, player by player in every step; the first step has the second set. */
		std::vector<FPlayerInput> Keys;
	};

	CARROTUSCORE_API TResult<FRecording> ReadRecording(std::span<const uint8> Bytes);
}
