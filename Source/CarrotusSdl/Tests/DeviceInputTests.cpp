#include "Input/DeviceInput.h"

#include "Input/HeldKeys.h"

#include <SDL3/SDL_touch.h>
#include <catch_amalgamated.hpp>

#include <string>

using namespace Carrotus;
using namespace Carrotus::Sdl;

namespace
{
	/** One of the American layout's keys, the only one there is without a window. */
	SDL_Event KeyEvent(SDL_Scancode Scancode, bool bDown, bool bRepeat = false, SDL_Keymod Modifiers = SDL_KMOD_NONE)
	{
		SDL_Event Event{};
		Event.type = bDown ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
		Event.key.scancode = Scancode;
		Event.key.key = SDL_GetKeyFromScancode(Scancode, SDL_KMOD_NONE, true);
		Event.key.mod = Modifiers;
		Event.key.down = bDown;
		Event.key.repeat = bRepeat;
		return Event;
	}

	struct FTaken
	{
		std::vector<std::string> Held;
		std::vector<std::string> Pressed;
		std::string Typed;
	};

	FTaken Take(FHeldKeys& Keys, bool bPlaying = false)
	{
		const FStepInput Input = Keys.Take(FControlBindings::Defaults(), bPlaying);
		return {{Input.KeysHeld.begin(), Input.KeysHeld.end()}, {Input.KeysPressed.begin(), Input.KeysPressed.end()}, std::string(Input.Typed)};
	}
}

TEST_CASE("The keyboard presses and types", "[Sdl]")
{
	FHeldKeys Keys;
	FDeviceInput Input(Keys);
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_W, true));
	FTaken Taken = Take(Keys);
	CHECK(Taken.Held == std::vector<std::string>{"W"});
	CHECK(Taken.Pressed == std::vector<std::string>{"W"});
	CHECK(Taken.Typed == "w");
	// As the keyboard repeats it.
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_W, true, true));
	Taken = Take(Keys);
	CHECK(Taken.Pressed == std::vector<std::string>{"W"});
	CHECK(Taken.Typed == "w");
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_W, false));
	CHECK(Take(Keys).Held.empty());

	Input.HandleEvent(KeyEvent(SDL_SCANCODE_J, true, false, SDL_KMOD_LSHIFT));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_1, true, false, SDL_KMOD_LSHIFT));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_SPACE, true));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_BACKSPACE, true));
	CHECK(Take(Keys).Typed == "J! \b");
	// With Ctrl or Alt it is no letter, and other keys have none.
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_Z, true, false, SDL_KMOD_LCTRL));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_X, true, false, SDL_KMOD_LALT));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_F5, true));
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_RETURN, true));
	Taken = Take(Keys);
	CHECK(Taken.Typed.empty());
	CHECK(Taken.Pressed == std::vector<std::string>{"Z", "X", "F5", "Enter"});
}

TEST_CASE("The mouse's buttons and wheel are keys, but a finger's are not", "[Sdl]")
{
	FHeldKeys Keys;
	FDeviceInput Input(Keys);
	SDL_Event Click{};
	Click.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
	Click.button.button = SDL_BUTTON_LEFT;
	Click.button.down = true;
	Click.button.which = SDL_TOUCH_MOUSEID;
	Input.HandleEvent(Click);
	CHECK(Take(Keys).Pressed.empty());
	Click.button.which = 1;
	Input.HandleEvent(Click);
	CHECK(Take(Keys).Held == std::vector<std::string>{"LeftMouseButton"});

	SDL_Event Wheel{};
	Wheel.type = SDL_EVENT_MOUSE_WHEEL;
	Wheel.wheel.integer_y = -2;
	Input.HandleEvent(Wheel);
	CHECK(Take(Keys).Pressed == std::vector<std::string>{"MouseScrollDown", "MouseScrollDown"});
	Wheel.wheel.integer_y = 1;
	Input.HandleEvent(Wheel);
	CHECK(Take(Keys).Pressed == std::vector<std::string>{"MouseScrollUp"});
}

TEST_CASE("Behind another window nothing is held", "[Sdl]")
{
	FHeldKeys Keys;
	FDeviceInput Input(Keys);
	Input.HandleEvent(KeyEvent(SDL_SCANCODE_RIGHT, true));
	CHECK(Take(Keys, true).Held == std::vector<std::string>{"Right"});
	SDL_Event Lost{};
	Lost.type = SDL_EVENT_WINDOW_FOCUS_LOST;
	Input.HandleEvent(Lost);
	CHECK(Take(Keys, true).Held.empty());
}
