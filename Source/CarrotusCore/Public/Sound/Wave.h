#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Sound
{
	/** A recorded sound of 16 bits. */
	struct FWave
	{
		struct FLoop
		{
			uint32 Start = 0;
			/** The frame behind the loop's last. */
			uint32 End = 0;
		};

		/** Frames in a second. */
		uint32 Rate = 44100;
		/** Values to a frame: one, or left and right. */
		int32 Sides = 1;
		std::vector<int16> Values;
		std::optional<FLoop> Loop;

		std::size_t Frames() const { return Values.size() / static_cast<std::size_t>(Sides); }
	};

	/** The sound as a WAV file, its loop in the chunk that samplers and sound editors read. */
	CARROTUSCORE_API std::vector<uint8> WriteWave(const FWave& Wave);

	/** A WAV file of whole or floating samples, whose first two sides count; an error saying why it cannot be read. */
	CARROTUSCORE_API TResult<FWave> ReadWave(std::span<const uint8> File);

	/** Left and right as one. */
	CARROTUSCORE_API FWave InOneSide(FWave Wave);
}
