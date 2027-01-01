#include "Timing/StepClock.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("Real time becomes whole steps without drifting", "[Timing]")
{
	FStepClock Clock(VgaRate);
	int64 Steps = 0;
	// An hour of pictures of a display at 143.856 Hz.
	constexpr int64 Picture = 6'951'396;
	constexpr int64 Pictures = 3'600 * FStepClock::NanosecondsPerSecond / Picture;
	for (int64 Index = 0; Index < Pictures; ++Index)
	{
		Steps += Clock.Advance(Picture);
	}
	CHECK(Steps == Pictures * Picture * VgaRate.Steps / VgaRate.Seconds / FStepClock::NanosecondsPerSecond);
	CHECK(Steps == 252'310);
}

TEST_CASE("The way to the next step is told and kept when the pace changes", "[Timing]")
{
	FStepClock Clock(FStepRate{100, 1});
	CHECK(Clock.Advance(25'000'000) == 2);
	CHECK(Clock.FractionToNext() == 0.5);
	Clock.SetRate({50, 1});
	CHECK(Clock.FractionToNext() == Catch::Approx(0.5));
	CHECK(Clock.Advance(9'000'000) == 0);
	CHECK(Clock.Advance(1'000'001) == 1);
}

TEST_CASE("Time the program was held up is let go", "[Timing]")
{
	FStepClock Clock(FStepRate{100, 1});
	CHECK(Clock.Advance(60 * FStepClock::NanosecondsPerSecond) == 25);
	CHECK(Clock.Advance(-5) == 0);
}
