#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** MACRO.n: somebody's play as the game shows it when nobody touches the menu. */
	struct FRecording
	{
		static constexpr int32 Count = 4;

		bool IsBonusStage() const { return BonusStage >= 0; }

		int16 BonusStage = -1;
		int16 Level = 0;
		int16 World = 0;
		/** A byte for every fourth step. */
		std::vector<uint8> Keys;
	};

	/** The file of a recording, counted from 1. */
	CARROTUSCORE_API std::string RecordingFile(int32 Number);
	CARROTUSCORE_API TResult<FRecording> ReadRecording(std::span<const uint8> Bytes);
}
