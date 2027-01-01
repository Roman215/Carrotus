#pragma once

#include "Input/Controllers.h"
#include "Input/TouchInput.h"

#include <SDL3/SDL_events.h>

namespace Carrotus::Sdl
{
	/** What the player does with the keyboard, the mouse's buttons, the controllers and their fingers, among the keys the game is told of. */
	class FDeviceInput
	{
	public:
		/** They outlast it. */
		explicit FDeviceInput(FHeldKeys& InKeys) : Keys(InKeys), Pads(InKeys), Fingers(InKeys) {}

		void HandleEvent(const SDL_Event& Event);

		FControllers& Controllers() { return Pads; }
		const FControllers& Controllers() const { return Pads; }
		FTouchInput& Touch() { return Fingers; }

	private:
		void TakeKey(const SDL_KeyboardEvent& Event);
		void TakeButton(const SDL_MouseButtonEvent& Event);
		void TakeWheel(const SDL_MouseWheelEvent& Event);

		FHeldKeys& Keys;
		FControllers Pads;
		FTouchInput Fingers;
	};
}
