#include "Input/TouchPad.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Sdl;

namespace
{
	constexpr float Across = 2.17f;

	const FTouchControl& ControlFor(const FTouchPad& Pad, std::optional<ETouch> Does)
	{
		const auto Found = std::ranges::find(Pad.Controls(), Does, &FTouchControl::Does);
		REQUIRE(Found != Pad.Controls().end());
		return *Found;
	}

	bool Has(const FTouchPad& Pad, ETouch Does)
	{
		return std::ranges::find(Pad.Controls(), std::optional(Does), &FTouchControl::Does) != Pad.Controls().end();
	}

	FTouchPad InPlay(bool bHasRun = true, bool bHasStick = false)
	{
		FTouchPad Pad;
		Pad.Follow({.Across = Across, .bPlays = true, .bHasRun = bHasRun, .bHasStick = bHasStick});
		return Pad;
	}
}

TEST_CASE("The touch pad's controls lie apart and on the display", "[Sdl]")
{
	for (const bool bPlays : {true, false})
	{
		for (const float Wide : {16.0f / 9.0f, 4.0f / 3.0f, Across})
		{
			FTouchPad Pad;
			Pad.Follow({.Across = Wide, .Scale = Wide < 1.5f ? 0.6f : 1.0f, .bPlays = bPlays, .bHasRun = true});
			for (const FTouchControl& Control : Pad.Controls())
			{
				CHECK((Control.X > Control.Radius && Control.X + Control.Radius < Wide && Control.Y > Control.Radius && Control.Y + Control.Radius < 1.0f));
				for (const FTouchControl& Other : Pad.Controls())
				{
					CHECK((&Other == &Control || std::hypot(Other.X - Control.X, Other.Y - Control.Y) > Other.Radius + Control.Radius));
				}
			}
		}
	}
}

TEST_CASE("Fingers hold the buttons they are on, and jump and fire together between the two", "[Sdl]")
{
	FTouchPad Pad = InPlay();
	const FTouchControl Jump = ControlFor(Pad, ETouch::Jump), Fire = ControlFor(Pad, ETouch::Fire);
	CHECK(Pad.Press(1, Jump.X, Jump.Y));
	CHECK(Pad.Held() == TouchBit(ETouch::Jump));
	CHECK(Pad.Press(2, Fire.X, Fire.Y));
	CHECK(Pad.Held() == (TouchBit(ETouch::Jump) | TouchBit(ETouch::Fire)));
	Pad.Release(1);
	CHECK(Pad.Held() == TouchBit(ETouch::Fire));
	// One finger slides from the one over both to the other.
	const float Share = Fire.Radius / (Jump.Radius + Fire.Radius);
	Pad.Move(2, Fire.X + (Jump.X - Fire.X) * Share, Fire.Y + (Jump.Y - Fire.Y) * Share);
	CHECK(Pad.Held() == (TouchBit(ETouch::Jump) | TouchBit(ETouch::Fire)));
	Pad.Move(2, Jump.X, Jump.Y);
	CHECK(Pad.Held() == TouchBit(ETouch::Jump));
	Pad.ReleaseAll();
	CHECK(Pad.Held() == 0);
	// Where there is nothing, nothing is pressed.
	CHECK_FALSE(Pad.Press(3, Across * 0.6f, 0.3f));
	CHECK(Pad.Held() == 0);
}

TEST_CASE("Run goes on until it is touched again, where there is any", "[Sdl]")
{
	FTouchPad Pad = InPlay();
	const FTouchControl Run = ControlFor(Pad, ETouch::Run);
	Pad.Press(1, Run.X, Run.Y);
	Pad.Release(1);
	CHECK(Pad.Held() == TouchBit(ETouch::Run));
	Pad.Press(1, Run.X, Run.Y);
	CHECK(Pad.Held() == 0);
	Pad.Release(1);
	Pad.Press(1, Run.X, Run.Y);
	Pad.Follow({.Across = Across, .bPlays = true, .bHasRun = false});
	CHECK_FALSE(Has(Pad, ETouch::Run));
	CHECK(Pad.Held() == 0);
}

TEST_CASE("Fire goes on until it is touched again where it may, and ends with what cannot", "[Sdl]")
{
	FTouchPad Pad = InPlay();
	const FTouchControl Jump = ControlFor(Pad, ETouch::Jump), Fire = ControlFor(Pad, ETouch::Fire);
	const auto Tap = [&](float X, float Y)
	{
		Pad.Press(1, X, Y);
		Pad.Release(1);
		return Pad.Held();
	};
	Pad.LetFireStay(true);
	CHECK(Tap(Fire.X, Fire.Y) == TouchBit(ETouch::Fire));
	Pad.Press(2, Jump.X, Jump.Y);
	CHECK(Pad.Held() == (TouchBit(ETouch::Jump) | TouchBit(ETouch::Fire)));
	// The thumb that jumps slides over it, and lands near it, and changes nothing.
	Pad.Move(2, Fire.X, Fire.Y);
	CHECK(Pad.Held() == TouchBit(ETouch::Fire));
	Pad.Release(2);
	const float Share = Fire.Radius / (Jump.Radius + Fire.Radius) * 1.05f;
	Pad.Press(2, Fire.X + (Jump.X - Fire.X) * Share, Fire.Y + (Jump.Y - Fire.Y) * Share);
	CHECK(Pad.Held() == (TouchBit(ETouch::Jump) | TouchBit(ETouch::Fire)));
	Pad.Release(2);
	CHECK(Tap(Fire.X, Fire.Y) == 0);

	// Something else is in hand, which takes a press each; and no shot is left over from it.
	Tap(Fire.X, Fire.Y);
	Pad.LetFireStay(false);
	CHECK(Pad.Held() == 0);
	CHECK(Tap(Fire.X, Fire.Y) == 0);
	Pad.Press(1, Fire.X, Fire.Y);
	CHECK(Pad.Held() == TouchBit(ETouch::Fire));
	Pad.LetFireStay(true);
	CHECK(Pad.Held() == 0);
	Pad.Release(1);

	Tap(Fire.X, Fire.Y);
	Pad.Follow({.Across = Across});
	Pad.Follow({.Across = Across, .bPlays = true, .bHasRun = true});
	CHECK(Pad.Held() == 0);
}

TEST_CASE("The cross holds one way or two, and down only when it is meant", "[Sdl]")
{
	FTouchPad Pad = InPlay();
	const FTouchControl Ways = ControlFor(Pad, std::nullopt);
	const auto At = [&](float X, float Y)
	{
		Pad.Move(1, Ways.X + X * Ways.Radius, Ways.Y + Y * Ways.Radius);
		return Pad.Held();
	};
	CHECK(Pad.Press(1, Ways.X + Ways.Radius * 0.7f, Ways.Y));
	CHECK(Pad.Held() == TouchBit(ETouch::Right));
	CHECK(At(0.05f, 0.05f) == 0);
	CHECK(At(0.8f, 0.5f) == TouchBit(ETouch::Right));
	CHECK(At(0.8f, 0.75f) == (TouchBit(ETouch::Right) | TouchBit(ETouch::Down)));
	CHECK(At(0.8f, 0.55f) == (TouchBit(ETouch::Right) | TouchBit(ETouch::Down)));
	CHECK(At(0.8f, 0.4f) == TouchBit(ETouch::Right));
	CHECK(At(0.8f, -0.55f) == (TouchBit(ETouch::Right) | TouchBit(ETouch::Up)));
	CHECK(At(-0.8f, -0.1f) == TouchBit(ETouch::Left));
	CHECK(At(0.0f, 0.9f) == TouchBit(ETouch::Down));
	// The finger may leave the cross for the buttons' side and holds on.
	Pad.Move(1, Across * 0.8f, Ways.Y);
	CHECK(Pad.Held() == TouchBit(ETouch::Right));
}

TEST_CASE("A stick comes to the finger that lands beside it", "[Sdl]")
{
	FTouchPad Pad = InPlay(true, true);
	const FTouchControl Ways = ControlFor(Pad, std::nullopt);
	const float Beside = Ways.X + Ways.Radius * 2.2f;
	CHECK(Pad.Press(1, Beside, Ways.Y));
	CHECK(Pad.Held() == 0);
	Pad.Move(1, Beside - Ways.Radius * 0.5f, Ways.Y);
	CHECK(Pad.Held() == TouchBit(ETouch::Left));
	CHECK(Pad.Push()[0] == Catch::Approx(-0.5f));
}

TEST_CASE("The menus have the ways one at a time, and two buttons", "[Sdl]")
{
	FTouchPad Pad;
	Pad.Follow({.Across = Across});
	CHECK((Has(Pad, ETouch::Confirm) && Has(Pad, ETouch::Back) && !Has(Pad, ETouch::Jump) && !Has(Pad, ETouch::Menu)));
	const FTouchControl Ways = ControlFor(Pad, std::nullopt);
	Pad.Press(1, Ways.X, Ways.Y + Ways.Radius * 0.8f);
	CHECK(Pad.Held() == TouchBit(ETouch::Down));
	// A little farther across than down it is still down.
	Pad.Move(1, Ways.X + Ways.Radius * 0.65f, Ways.Y + Ways.Radius * 0.6f);
	CHECK(Pad.Held() == TouchBit(ETouch::Down));
	Pad.Move(1, Ways.X + Ways.Radius * 0.9f, Ways.Y + Ways.Radius * 0.4f);
	CHECK(Pad.Held() == TouchBit(ETouch::Right));
	// As play begins under the finger nothing is held.
	Pad.Follow({.Across = Across, .bPlays = true});
	CHECK(Pad.Held() == 0);
}

TEST_CASE("On a tablet the touch pad is no larger than on a phone", "[Sdl]")
{
	CHECK(FTouchPad::ScaleFor(400.0f) == 1.0f);
	CHECK(FTouchPad::ScaleFor(800.0f) == Catch::Approx(0.5375f));
	CHECK(FTouchPad::ScaleFor(0.0f) == 1.0f);
}
