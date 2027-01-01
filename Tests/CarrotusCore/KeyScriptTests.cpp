#include "Shell/KeyScript.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("A key script taps, holds, types and points at its times", "[Run]")
{
	std::optional<FKeyScript> Script = FKeyScript::Parse("100:Enter,50:+2.Gamepad_DPad_Left,0:'HI<,10:-2.Gamepad_DPad_Left,0:@640x360");
	REQUIRE(Script);
	CHECK(Script->TakeDue(0.099).empty());
	{
		const auto Due = Script->TakeDue(0.1);
		REQUIRE(Due.size() == 1);
		CHECK((Due[0].Key == "Enter" && Due[0].bDown && Due[0].Controller == 0));
	}
	{
		const auto Due = Script->TakeDue(0.15);
		REQUIRE(Due.size() == 2);
		CHECK((Due[0].Key == "Gamepad_DPad_Left" && Due[0].bDown && Due[0].Controller == 1));
		CHECK((Due[1].Key.empty() && Due[1].Typed == "HI\b"));
	}
	{
		const auto Due = Script->TakeDue(0.17);
		REQUIRE(Due.size() == 2);
		CHECK((Due[0].Key == "Gamepad_DPad_Left" && !Due[0].bDown));
		CHECK((Due[1].Key.empty() && Due[1].Typed.empty() && Due[1].Place == FPointerPlace{640, 360}));
	}
	// The tap from the beginning ends while the others go on.
	const auto Due = Script->TakeDue(10.0);
	REQUIRE(Due.size() == 1);
	CHECK((Due[0].Key == "Enter" && !Due[0].bDown && Due[0].At == 180));
	CHECK(Script->TakeDue(20.0).empty());
}

TEST_CASE("What is no key script is told apart from an empty one", "[Run]")
{
	REQUIRE(FKeyScript::Parse(""));
	CHECK(FKeyScript::Parse("")->All().empty());
	for (const char* const Text : {"Enter", "a:Enter", "10:", "10:'", "10:+", "10:@640", "10:@axb", "10:x.Enter", "10:2.", "-5:Enter"})
	{
		CAPTURE(Text);
		CHECK_FALSE(FKeyScript::Parse(Text));
	}
}
