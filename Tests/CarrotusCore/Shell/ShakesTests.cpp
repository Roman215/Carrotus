#include "Shell/Shakes.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr FRumble Still{};

	/** How many steps one of them goes on shaking. */
	int32 StepsUntilStill(FShakes& Shakes, std::size_t Controller)
	{
		constexpr int32 Most = 1000;
		int32 Steps = 0;
		for (; Steps < Most && Shakes.Now()[Controller] != Still; ++Steps)
		{
			Shakes.Step();
		}
		return Steps;
	}
}

TEST_CASE("Only the controller of whom something happens to shakes, less and less", "[Shell][Shakes]")
{
	FShakes Shakes;
	CHECK(Shakes.Now() == FRumbles{});
	Shakes.Feel(std::nullopt, {.bHurt = true, .Blast = 1.0f});
	Shakes.Feel(3, {});
	CHECK(Shakes.Now() == FRumbles{});
	Shakes.Feel(1, {.bHurt = true});
	CHECK(Shakes.Now()[0] == Still);
	FRumble Before = Shakes.Now()[1];
	CHECK(Before.Large > 0.0f);
	CHECK(Before.Large <= 1.0f);
	Shakes.Step();
	CHECK(Shakes.Now()[1].Large < Before.Large);
	CHECK(StepsUntilStill(Shakes, 1) < 70);
	CHECK(Shakes.Now() == FRumbles{});
}

TEST_CASE("A controller put down for another while it shakes comes to rest", "[Shell][Shakes]")
{
	FShakes Shakes;
	Shakes.Feel(0, {.bDies = true});
	Shakes.Step();
	Shakes.Feel(1, {.bHurt = true});
	CHECK(StepsUntilStill(Shakes, 0) < 70);
	Shakes.Feel(1, {.bHurt = true});
	CHECK(Shakes.Now()[0] == Still);
	Shakes.Feel(0, {.bDies = true});
	Shakes.Feel(std::nullopt, {.bHurt = true});
	CHECK(StepsUntilStill(Shakes, 0) < 70);
}

TEST_CASE("The harder of two shakes counts, and one that has nearly gone gives way", "[Shell][Shakes]")
{
	FShakes Shakes;
	Shakes.Feel(0, {.Blast = 0.25f});
	const FRumble Far = Shakes.Now()[0];
	Shakes.Feel(0, {.Blast = 1.0f});
	const FRumble Near = Shakes.Now()[0];
	CHECK(Far.Large < Near.Large);
	Shakes.Feel(0, {.Blast = 0.25f});
	CHECK(Shakes.Now()[0] == Near);
	Shakes.Feel(0, {.bHurt = true, .bDies = true});
	const FRumble Dies = Shakes.Now()[0];
	CHECK(Dies.Large > Near.Large);
	Shakes.Feel(0, {.bHurt = true});
	CHECK(Shakes.Now()[0] == Dies);
	while (Shakes.Now()[0].Large > Far.Large)
	{
		Shakes.Step();
	}
	Shakes.Feel(0, {.bHurt = true});
	CHECK(Shakes.Now()[0].Large > Far.Large);
	CHECK(Shakes.Now()[0].Large < Dies.Large);
}
