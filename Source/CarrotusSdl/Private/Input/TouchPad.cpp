#include "Input/TouchPad.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>

namespace Carrotus::Sdl
{
	namespace
	{
		struct FSpot
		{
			ETouch Does = ETouch::Jump;
			/** On a phone, in its heights: from the right side in and from the bottom up. */
			float In = 0.0f;
			float Up = 0.0f;
			float Radius = 0.0f;
		};
		constexpr FSpot Jump{ETouch::Jump, 0.17f, 0.21f, 0.095f}, Fire{ETouch::Fire, 0.37f, 0.15f, 0.085f}, Weapon{ETouch::Weapon, 0.12f, 0.44f, 0.06f},
			Run{ETouch::Run, 0.31f, 0.37f, 0.06f}, Menu{ETouch::Menu, 0.10f, 0.90f, 0.05f}, Confirm{ETouch::Confirm, 0.17f, 0.21f, 0.095f}, Back{ETouch::Back, 0.37f, 0.15f, 0.075f};

		/** The ways' middle, from the left side in and from the bottom up. */
		constexpr float WaysIn = 0.25f, WaysUp = 0.29f, CrossRadius = 0.2f, StickRadius = 0.17f;
		/** The ways are the finger's that lands in this part of the display's width, below its upper edge. */
		constexpr float WaysSide = 0.45f, WaysBelow = 0.3f;

		/** A finger counts on a button this far past its edge, in its radii; the nearest one's where two are in reach. */
		constexpr float Reach = 1.25f;
		/** And holds jump and fire together so near to both. */
		constexpr float ReachOfBoth = 1.2f;

		/** In the ways' radii: how far from the middle a finger holds one. */
		constexpr float HeldFrom = 0.22f;
		/** How far off one way, of how far along it, the next is held with it, or still is. Down is the way that does something else in the air. */
		constexpr float SlantUp = 0.6f, SlantUpStill = 0.45f, SlantDown = 0.8f, SlantDownStill = 0.62f;
		/** How many times farther another way has to be in the menus, to be taken in place of the one that is held. */
		constexpr float Clearly = 1.4f;

		/** Android's own unit: 160 of them are an inch. A phone held across is about so high, and the smallest scale. */
		constexpr float PhoneHeight = 430.0f, LeastScale = 0.5f;
	}

	float FTouchPad::ScaleFor(float Height) { return Height > 0.0f ? std::clamp(PhoneHeight / Height, LeastScale, 1.0f) : 1.0f; }

	void FTouchPad::Follow(const FLayout& Layout)
	{
		if (Layout != Laid)
		{
			ReleaseAll();
			Laid = Layout;
			Place();
		}
	}

	void FTouchPad::LetFireStay(bool bStays)
	{
		if (bStays != bFireStays)
		{
			bFireStays = bStays;
			bFires = false;
			Take();
		}
	}

	void FTouchPad::Place()
	{
		Placed.clear();
		const auto Add = [this](std::initializer_list<FSpot> Spots)
		{
			for (const FSpot& Spot : Spots)
			{
				const float Down = Spot.Up > 0.5f ? (1.0f - Spot.Up) * Laid.Scale : 1.0f - Spot.Up * Laid.Scale;
				Placed.push_back({Spot.Does, Laid.Across - Spot.In * Laid.Scale, Down, Spot.Radius * Laid.Scale});
			}
		};
		Placed.push_back({std::nullopt, WaysIn * Laid.Scale, 1.0f - WaysUp * Laid.Scale, (Laid.bHasStick ? StickRadius : CrossRadius) * Laid.Scale});
		if (!Laid.bPlays)
		{
			Add({Confirm, Back});
			return;
		}
		Add({Jump, Fire, Weapon, Menu});
		if (Laid.bHasRun)
		{
			Add({Run});
		}
	}

	uint32 FTouchPad::Under(float X, float Y) const
	{
		uint32 Nearest = 0, Both = 0;
		float Least = Reach;
		for (const FTouchControl& Control : Placed)
		{
			if (!Control.Does)
			{
				continue;
			}
			const float Away = std::hypot(X - Control.X, Y - Control.Y) / Control.Radius;
			if (Away <= Least)
			{
				Nearest = TouchBit(*Control.Does);
				Least = Away;
			}
			if ((Control.Does == ETouch::Jump || Control.Does == ETouch::Fire) && Away <= ReachOfBoth)
			{
				Both |= TouchBit(*Control.Does);
			}
		}
		constexpr uint32 JumpAndFire = TouchBit(ETouch::Jump) | TouchBit(ETouch::Fire);
		return Both == JumpAndFire && !bFireStays ? Both : Nearest;
	}

	bool FTouchPad::Press(uint64 Finger, float X, float Y)
	{
		if (Placed.empty())
		{
			return false;
		}
		Release(Finger);
		FFinger Landed{Finger, false, X, Y, X, Y};
		const uint32 On = Under(X, Y);
		const FTouchControl& Ways = Placed.front();
		if (On == 0 && WaysFinger() == nullptr && X < Laid.Across * WaysSide && Y > WaysBelow)
		{
			Landed.bWays = true;
			// The cross is where it is drawn, wherever the finger lands; the stick comes to one that lands beside it.
			if (!Laid.bHasStick || std::hypot(X - Ways.X, Y - Ways.Y) <= Ways.Radius * Reach)
			{
				Landed.FromX = Ways.X;
				Landed.FromY = Ways.Y;
			}
		}
		if ((On & TouchBit(ETouch::Run)) != 0)
		{
			bRuns = !bRuns;
		}
		if (bFireStays && (On & TouchBit(ETouch::Fire)) != 0)
		{
			bFires = !bFires;
		}
		Fingers.push_back(Landed);
		Take();
		return On != 0 || Landed.bWays;
	}

	void FTouchPad::Move(uint64 Finger, float X, float Y)
	{
		if (const auto Found = std::ranges::find(Fingers, Finger, &FFinger::Id); Found != Fingers.end())
		{
			Found->X = X;
			Found->Y = Y;
			Take();
		}
	}

	void FTouchPad::Release(uint64 Finger)
	{
		std::erase_if(Fingers, [Finger](const FFinger& Each) { return Each.Id == Finger; });
		Take();
	}

	void FTouchPad::ReleaseAll()
	{
		Fingers.clear();
		bFires = false;
		Take();
	}

	const FTouchPad::FFinger* FTouchPad::WaysFinger() const
	{
		const auto Found = std::ranges::find(Fingers, true, &FFinger::bWays);
		return Found != Fingers.end() ? &*Found : nullptr;
	}

	std::array<float, 2> FTouchPad::WaysAt() const
	{
		const FFinger* const Finger = WaysFinger();
		const float Radius = Finger != nullptr ? Placed.front().Radius : 1.0f;
		return Finger != nullptr ? std::array{(Finger->X - Finger->FromX) / Radius, (Finger->Y - Finger->FromY) / Radius} : std::array<float, 2>{};
	}

	std::array<float, 2> FTouchPad::Push() const
	{
		if (Laid.bHasStick)
		{
			const std::array<float, 2> At = WaysAt();
			const float Far = std::max(std::hypot(At[0], At[1]), 1.0f);
			return {At[0] / Far, At[1] / Far};
		}
		const auto Side = [this](ETouch Less, ETouch More) { return ((Holds & TouchBit(More)) != 0 ? 1.0f : 0.0f) - ((Holds & TouchBit(Less)) != 0 ? 1.0f : 0.0f); };
		return {Side(ETouch::Left, ETouch::Right), Side(ETouch::Up, ETouch::Down)};
	}

	uint32 FTouchPad::WaysHeld() const
	{
		const std::array<float, 2> At = WaysAt();
		const float Across = std::abs(At[0]), Down = std::abs(At[1]);
		if (std::hypot(Across, Down) < HeldFrom)
		{
			return 0;
		}
		const uint32 Sideways = TouchBit(At[0] < 0.0f ? ETouch::Left : ETouch::Right), Upright = TouchBit(At[1] < 0.0f ? ETouch::Up : ETouch::Down);
		if (!Laid.bPlays)
		{
			// One at a time, and no going to and fro where a finger lies between two.
			const bool bWasUpright = (Holds & Upright) != 0, bWasSideways = (Holds & Sideways) != 0;
			return Across > Down * (bWasUpright ? Clearly : bWasSideways ? 1.0f / Clearly : 1.0f) ? Sideways : Upright;
		}
		const bool bIsDown = At[1] > 0.0f;
		const bool bWasBoth = (Holds & Sideways) != 0 && (Holds & Upright) != 0;
		const float Slant = bIsDown ? (bWasBoth ? SlantDownStill : SlantDown) : bWasBoth ? SlantUpStill : SlantUp;
		return (Across >= Down || Across > Down * Slant ? Sideways : 0u) | (Down >= Across || Down > Across * Slant ? Upright : 0u);
	}

	void FTouchPad::Take()
	{
		uint32 Now = Placed.empty() ? 0u : WaysHeld();
		for (const FFinger& Finger : Fingers)
		{
			Now |= Finger.bWays ? 0u : Under(Finger.X, Finger.Y);
		}
		// What stays on has been turned on or off as its finger landed.
		Holds = Now & ~(TouchBit(ETouch::Run) | (bFireStays ? TouchBit(ETouch::Fire) : 0u));
	}
}
