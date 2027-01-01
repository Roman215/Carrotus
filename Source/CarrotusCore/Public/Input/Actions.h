#pragma once

#include "Foundation/Types.h"

#include <array>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus
{
	/** What a player can do, in one control scheme for both games: the same action on the same key in each that has it. */
	enum class EAction : uint8
	{
		Left,
		Right,
		Up,
		Down,
		Jump,
		Fire,
		NextWeapon,
		Run,
		Weapon1,
		Weapon2,
		Weapon3,
		Weapon4,
		Weapon5,
		Weapon6,
		Weapon7,
		Weapon8,
		Weapon9,
		/** Opens the menu of a game being played. */
		Menu,
		Pause,
		Confirm,
		Cancel,
	};

	inline constexpr int32 ActionCount = 21;

	/** As many controllers are told apart, each for a player of its own. */
	inline constexpr int32 ControllerCount = 4;

	/** The controllers that went away while the game runs, a bit for each by its number. */
	struct FLostControllers
	{
		uint32 All = 0;
		/** The latest key of all had gone down on this one. */
		uint32 InUse = 0;
	};

	/** Where the mouse points, in pixels of the display from the picture's upper left corner. */
	struct FPointerPlace
	{
		int32 X = 0;
		int32 Y = 0;

		bool operator==(const FPointerPlace&) const = default;
	};

	/** What the player does in a step, read once at its start. The texts are gone with the next step. */
	struct FStepInput
	{
		static constexpr char Backspace = '\b';

		/** The actions held now, and those pressed and let go again since the last step. */
		uint32 Held = 0;
		/** Those of each controller by itself. */
		std::array<uint32, ControllerCount> HeldByController{};
		/** The keys behind them and all others, by the engine's names. */
		std::span<const std::string> KeysHeld;
		/** Went down since the last step, in their order. A keyboard that repeats a held key presses it again. */
		std::span<const std::string> KeysPressed;
		/** The controller that the latest key of all went down on, in this step or before; none after one of the keyboard or the mouse. */
		std::optional<int32> LatestController;
		/** The controller used last, whatever was pressed since. */
		int32 UsedController = 0;
		/** Each until it is back or anything is pressed. */
		FLostControllers Lost;
		/** What was typed since the last step, Backspace among it. */
		std::string_view Typed;
		/** Nothing while the mouse is elsewhere. */
		std::optional<FPointerPlace> Pointer;

		static constexpr uint32 Bit(EAction Action) { return 1u << static_cast<uint32>(Action); }
		constexpr bool IsHeld(EAction Action) const { return (Held & Bit(Action)) != 0; }
	};
}
