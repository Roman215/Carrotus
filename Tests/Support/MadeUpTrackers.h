#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Tests
{
	/** The kinds of music the second game knows and none of its levels has. */
	enum class ETracker : uint8
	{
		Multi,
		Composer,
		OldScream,
		Farandole,
		Poly,
		Ultra,
		Fast,
	};
	inline constexpr int32 TrackerCount = 7;

	/** A file of one of them with random notes, effects and samples. The oracle's digests were made of the same ones. */
	std::vector<uint8> MakeUpTrackerSong(ETracker Kind, uint32 Seed);
}
