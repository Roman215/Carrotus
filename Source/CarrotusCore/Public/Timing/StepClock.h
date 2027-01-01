#pragma once

#include "Foundation/Types.h"

namespace Carrotus
{
	/** How many steps a game takes in how many seconds, both whole numbers. */
	struct FStepRate
	{
		int64 Steps = 70;
		int64 Seconds = 1;

		friend bool operator==(const FStepRate&, const FStepRate&) = default;
	};

	/**
	 * A picture of 320 x 200 on a VGA card, once for each turn of its beam: 25,175,000 pixels a second, and 800 x 449 of them
	 * to a picture. That is 70.086 a second.
	 */
	inline constexpr FStepRate VgaRate{125'875, 1'796};

	/** Turns real time, in nanoseconds, into whole steps of a game. What is left over is kept exactly, so nothing drifts. */
	class FStepClock
	{
	public:
		static constexpr int64 NanosecondsPerSecond = 1'000'000'000;
		/** Time longer than this at once is time the program was held up: it is let go instead of being made up for. */
		static constexpr int64 LongestWait = NanosecondsPerSecond / 4;

		explicit FStepClock(FStepRate InRate = {}) : Rate(InRate) {}

		/** Moves time on, and says how many steps fell into it. */
		CARROTUSCORE_API int32 Advance(int64 Nanoseconds);

		/** How far time is on its way to the next step, from 0 up to 1. */
		CARROTUSCORE_API double FractionToNext() const;

		/** The game changes its pace; the way already gone to the next step is kept. */
		CARROTUSCORE_API void SetRate(FStepRate InRate);

	private:
		int64 UnitsPerStep() const { return Rate.Seconds * NanosecondsPerSecond; }

		FStepRate Rate;
		/** Time since the last step, in nanoseconds times the steps of the rate. */
		int64 Gone = 0;
	};
}
