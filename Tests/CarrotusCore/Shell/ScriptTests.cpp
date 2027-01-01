#include "Shell/Script.h"

#include <catch_amalgamated.hpp>
#include <memory>
#include <vector>

using namespace Carrotus;

namespace
{
	TScript<int> WaitFor(int Steps, std::vector<int>& Done)
	{
		for (int Step = 0; Step < Steps; ++Step)
		{
			co_await FNextStep{};
		}
		Done.push_back(Steps);
		co_return Steps * 10;
	}

	TScript<> Two(std::vector<int>& Done)
	{
		const int First = co_await WaitFor(2, Done);
		const int Second = co_await WaitFor(0, Done);
		Done.push_back(First + Second);
		co_await FNextStep{};
		Done.push_back(-1);
	}

	TScript<> Hold(std::shared_ptr<int> Held)
	{
		for (;;)
		{
			++*Held;
			co_await FNextStep{};
		}
	}
}

TEST_CASE("A script goes on from where it waits, through the scripts it awaits", "[Shell]")
{
	std::vector<int> Done;
	FScriptRun Run;
	Run.Begin(Two(Done));
	CHECK(Run.Step());
	CHECK(Run.Step());
	CHECK(Done.empty());
	CHECK(Run.Step());
	CHECK(Done == std::vector{2, 0, 20});
	CHECK_FALSE(Run.Step());
	CHECK(Done.back() == -1);
	CHECK_FALSE(Run.Step());
	CHECK(Done.size() == 4);
}

TEST_CASE("A script given up lets go of what it holds", "[Shell]")
{
	const auto Held = std::make_shared<int>(0);
	{
		FScriptRun Run;
		Run.Begin(Hold(Held));
		Run.Step();
		Run.Step();
		CHECK(*Held == 2);
		CHECK(Held.use_count() == 2);
		std::vector<int> Done;
		Run.Begin(Two(Done));
		CHECK(Held.use_count() == 1);
		Run.Step();
	}
	CHECK(Held.use_count() == 1);
}
