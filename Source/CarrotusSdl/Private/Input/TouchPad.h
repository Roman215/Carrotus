#pragma once

#include "Foundation/Types.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Sdl
{
	/** What a finger does on a touch screen. */
	enum class ETouch : uint8
	{
		Left,
		Right,
		Up,
		Down,
		Jump,
		Fire,
		Weapon,
		/** Goes on until it is touched again: the thumb is needed for the others. */
		Run,
		Menu,
		Confirm,
		Back,
	};
	inline constexpr int32 TouchCount = 11;

	constexpr uint32 TouchBit(ETouch Touch) { return 1u << static_cast<uint32>(Touch); }

	/** A control of the touch pad where it is drawn: in heights of the display from its upper left corner. */
	struct FTouchControl
	{
		/** What it is for; the four ways have none. */
		std::optional<ETouch> Does;
		float X = 0.0f;
		float Y = 0.0f;
		float Radius = 0.0f;
	};

	/**
	 * A controller drawn on a touch screen: the ways at the left, as a cross or as a stick that comes to the finger, and the buttons at the right. A
	 * finger holds the button under it and slides from one to the next; between jump and fire it holds both. In the menus there are the
	 * ways and two buttons, and one way at a time.
	 */
	class FTouchPad
	{
	public:
		/** What it is to have; its fingers are lifted where that changes. */
		struct FLayout
		{
			/** The display's width in its heights. */
			float Across = 0.0f;
			/** How large the controls are, a phone's being 1. */
			float Scale = 1.0f;
			bool bPlays = false;
			/** Something is done faster while run is held. */
			bool bHasRun = false;
			bool bHasStick = false;

			bool operator==(const FLayout&) const = default;
		};
		void Follow(const FLayout& Layout);
		/** The button to fire is one like run while that is so. Then it takes a finger of its own, not one between it and jump. */
		void LetFireStay(bool bStays);
		/** The scale for a display so many density-independent pixels high: a tablet's hands are no larger than a phone's. */
		static float ScaleFor(float Height);

		/** A finger put down; whether that was on a control. */
		bool Press(uint64 Finger, float X, float Y);
		void Move(uint64 Finger, float X, float Y);
		void Release(uint64 Finger);
		void ReleaseAll();

		/** A TouchBit for all that is held now. */
		uint32 Held() const { return Holds | (bRuns && Laid.bHasRun ? TouchBit(ETouch::Run) : 0u) | (bFires ? TouchBit(ETouch::Fire) : 0u); }

		/** Those of the ways first. */
		std::span<const FTouchControl> Controls() const { return Placed; }
		const FLayout& Layout() const { return Laid; }
		bool IsHeld(const FTouchControl& Control) const { return Control.Does ? (Held() & TouchBit(*Control.Does)) != 0 : WaysFinger() != nullptr; }
		/** How far the stick is pushed, of its radius, or which ways the cross is, -1 or 1 each. */
		std::array<float, 2> Push() const;

	private:
		struct FFinger
		{
			uint64 Id = 0;
			bool bWays = false;
			/** Where it is, and where the ways' middle is for it. */
			float X = 0.0f;
			float Y = 0.0f;
			float FromX = 0.0f;
			float FromY = 0.0f;
		};

		void Place();
		uint32 Under(float X, float Y) const;
		const FFinger* WaysFinger() const;
		/** Where the finger on the ways is, from their middle in their radii. */
		std::array<float, 2> WaysAt() const;
		uint32 WaysHeld() const;
		void Take();

		FLayout Laid;
		std::vector<FTouchControl> Placed;
		std::vector<FFinger> Fingers;
		uint32 Holds = 0;
		bool bRuns = false;
		bool bFireStays = false;
		bool bFires = false;
	};
}
