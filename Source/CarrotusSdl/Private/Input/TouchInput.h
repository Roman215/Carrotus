#pragma once

#include "Input/RepeatedKeys.h"
#include "Input/TouchPad.h"

#include <SDL3/SDL_events.h>

#include <array>
#include <string>

namespace Carrotus
{
	class IGameShell;
	struct FPlayerSettings;
}

namespace Carrotus::Sdl
{
	/**
	 * The fingers on a touch screen. They work a pad drawn over the game, which presses the first controller's buttons for what its own do; what has a
	 * pointer is touched itself instead. The pad comes with the first touch and goes when the player takes a controller or a keyboard; a phone has it from
	 * the start.
	 */
	class FTouchInput
	{
	public:
		/** They outlast it. */
		explicit FTouchInput(FHeldKeys& InKeys);

		void HandleEvent(const SDL_Event& Event);
		/** Once a frame: the pad is as the game wants it that runs, if one does, and as the player has it. The system's keyboard comes where letters are written. */
		void Follow(SDL_Window* Window, const IGameShell* Playing, const FPlayerSettings& Settings, Uint64 Now);

		/** The pad is to be drawn. */
		bool IsShown() const { return bShown; }
		const FTouchPad& Pad() const { return Drawn; }
		/** A finger is what the mouse is elsewhere. */
		bool IsPointer() const { return bPoints; }

	private:
		/** Presses and releases what the pad's buttons stand for now. */
		void TakeHeld(Uint64 Now);
		void FollowKeyboard(SDL_Window* Window, bool bWrites);

		FTouchPad Drawn;
		FRepeatedKeys Keys;
		/** What each touch presses by the player's settings, and has pressed while it is held. */
		std::array<std::string, TouchCount> Meant;
		std::array<std::string, TouchCount> Pressed;
		/** The player has used it last. */
		bool bUsed;
		bool bShown = false;
		bool bPoints = false;
		bool bKeyboard = false;
	};
}
