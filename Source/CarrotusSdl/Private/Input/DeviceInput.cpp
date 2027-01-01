#include "Input/DeviceInput.h"

#include "Input/HeldKeys.h"
#include "Kit/KeyNames.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_touch.h>
#include <SDL3/SDL_video.h>

#include <cmath>
#include <cstdlib>

namespace Carrotus::Sdl
{
	namespace
	{
		/**
		 * The letter a key types by the player's own layout; 0 for none. SDL's text input would open the system's input method with it, which
		 * takes the keys the game is played with for itself where one is in use.
		 */
		char LetterOf(const SDL_KeyboardEvent& Event)
		{
			if (Event.scancode == SDL_SCANCODE_BACKSPACE)
			{
				return FStepInput::Backspace;
			}
			if ((Event.mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI | SDL_KMOD_LALT)) != 0)
			{
				return 0;
			}
			const SDL_Keycode Typed = SDL_GetKeyFromScancode(Event.scancode, Event.mod, false);
			return ' ' <= Typed && Typed <= '~' ? static_cast<char>(Typed) : 0;
		}
	}

	void FDeviceInput::HandleEvent(const SDL_Event& Event)
	{
		Fingers.HandleEvent(Event);
		if (Pads.HandleEvent(Event))
		{
			return;
		}
		switch (Event.type)
		{
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP: TakeKey(Event.key); break;
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP: TakeButton(Event.button); break;
		case SDL_EVENT_MOUSE_WHEEL: TakeWheel(Event.wheel); break;
		// What is held is let go: its release then goes elsewhere.
		case SDL_EVENT_WINDOW_FOCUS_LOST: Keys.ReleaseAll(); break;
		default: break;
		}
	}

	void FDeviceInput::TakeButton(const SDL_MouseButtonEvent& Event)
	{
		const std::string_view Name = SdlKit::MouseButtonName(Event.button);
		const bool bIsFinger = Event.which == SDL_TOUCH_MOUSEID;
		if (Name.empty() || (bIsFinger && Event.down && !Fingers.IsPointer()))
		{
			return;
		}
		if (bIsFinger && Event.down)
		{
			// It was nowhere before it came down here.
			const float Density = SDL_GetWindowPixelDensity(SDL_GetWindowFromID(Event.windowID));
			Keys.PointAt(FPointerPlace{static_cast<int32>(std::floor(Event.x * Density)), static_cast<int32>(std::floor(Event.y * Density))});
		}
		Event.down ? Keys.Press(Name) : Keys.Release(Name);
	}

	void FDeviceInput::TakeKey(const SDL_KeyboardEvent& Event)
	{
		// A phone's way back leads out of a menu, and to one from play.
		const std::string_view Name = Event.scancode == SDL_SCANCODE_AC_BACK ? "Escape" : SdlKit::KeyName(Event);
		if (!Name.empty())
		{
			!Event.down ? Keys.Release(Name) : Event.repeat ? Keys.Repeat(Name) : Keys.Press(Name);
		}
		if (const char Letter = Event.down ? LetterOf(Event) : char(0); Letter != 0)
		{
			Keys.Type(Letter);
		}
	}

	void FDeviceInput::TakeWheel(const SDL_MouseWheelEvent& Event)
	{
		const std::string_view Name = Event.integer_y > 0 ? "MouseScrollUp" : "MouseScrollDown";
		for (int32 Turns = std::abs(Event.integer_y); Turns > 0; --Turns)
		{
			Keys.Press(Name);
			Keys.Release(Name);
		}
	}
}
