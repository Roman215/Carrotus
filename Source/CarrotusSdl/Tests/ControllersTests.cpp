#include "Input/Controllers.h"

#include "Input/HeldKeys.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_joystick.h>
#include <SDL3/SDL_timer.h>
#include <catch_amalgamated.hpp>

#include <algorithm>
#include <string>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Sdl;

namespace
{
	/** A gamepad there is only here, with the controls all of them have. */
	class FMadeUpGamepad
	{
	public:
		explicit FMadeUpGamepad(const char* Name, Uint16 Vendor = 0, Uint16 Product = 0)
		{
			SDL_VirtualJoystickDesc Kind;
			SDL_INIT_INTERFACE(&Kind);
			Kind.type = SDL_JOYSTICK_TYPE_GAMEPAD;
			Kind.vendor_id = Vendor;
			Kind.product_id = Product;
			Kind.naxes = SDL_GAMEPAD_AXIS_COUNT;
			Kind.nbuttons = SDL_GAMEPAD_BUTTON_DPAD_RIGHT + 1;
			Kind.name = Name;
			Kind.userdata = this;
			Kind.Rumble = [](void* Self, Uint16 Large, Uint16 Small)
			{
				static_cast<FMadeUpGamepad*>(Self)->Motors = {Large, Small};
				return true;
			};
			Id = SDL_AttachVirtualJoystick(&Kind);
			Joystick = SDL_OpenJoystick(Id);
		}

		~FMadeUpGamepad() { Unplug(); }

		void Unplug()
		{
			if (Joystick != nullptr)
			{
				SDL_CloseJoystick(Joystick);
				SDL_DetachVirtualJoystick(Id);
				Joystick = nullptr;
			}
		}

		void Press(SDL_GamepadButton Button, bool bDown) const { SDL_SetJoystickVirtualButton(Joystick, Button, bDown); }
		void Move(SDL_GamepadAxis Axis, Sint16 Value) const { SDL_SetJoystickVirtualAxis(Joystick, Axis, Value); }

		struct FMotors
		{
			Uint16 Large = 0;
			Uint16 Small = 0;

			bool operator==(const FMotors&) const = default;
		};

		SDL_JoystickID Id = 0;
		FMotors Motors;

	private:
		SDL_Joystick* Joystick = nullptr;
	};

	/** SDL as the program has it, but for the gamepads that are really plugged in here: their events go nowhere. */
	class FPlugged
	{
	public:
		FPlugged()
		{
			SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
			REQUIRE(SDL_InitSubSystem(SDL_INIT_GAMEPAD));
			SDL_FlushEvents(SDL_EVENT_FIRST, SDL_EVENT_LAST);
		}

		~FPlugged() { SDL_QuitSubSystem(SDL_INIT_GAMEPAD); }

		/** What has happened to the gamepads named goes to the controllers. */
		void Tell(FControllers& Controllers, std::initializer_list<SDL_JoystickID> Ids)
		{
			SDL_UpdateGamepads();
			for (SDL_Event Event; SDL_PollEvent(&Event);)
			{
				if (std::ranges::find(Ids, Event.gdevice.which) != Ids.end())
				{
					Controllers.HandleEvent(Event);
				}
			}
		}
	};

	std::vector<std::string> HeldOf(FHeldKeys& Keys)
	{
		const FStepInput Input = Keys.Take(FControlBindings::Defaults(), true);
		return {Input.KeysHeld.begin(), Input.KeysHeld.end()};
	}
}

TEST_CASE("A gamepad's controls are the engine's keys by their places", "[Sdl]")
{
	FPlugged Plugged;
	FHeldKeys Keys;
	FControllers Controllers(Keys);
	const FMadeUpGamepad Pad("Made Up");
	Plugged.Tell(Controllers, {Pad.Id});
	CHECK(Controllers.IsThere(0));
	CHECK_FALSE(Controllers.IsThere(1));

	constexpr std::pair<SDL_GamepadButton, const char*> Buttons[] = {{SDL_GAMEPAD_BUTTON_SOUTH, "Gamepad_FaceButton_Bottom"}, {SDL_GAMEPAD_BUTTON_EAST, "Gamepad_FaceButton_Right"},
		{SDL_GAMEPAD_BUTTON_WEST, "Gamepad_FaceButton_Left"}, {SDL_GAMEPAD_BUTTON_NORTH, "Gamepad_FaceButton_Top"}, {SDL_GAMEPAD_BUTTON_START, "Gamepad_Special_Right"},
		{SDL_GAMEPAD_BUTTON_BACK, "Gamepad_Special_Left"}, {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, "Gamepad_LeftShoulder"}, {SDL_GAMEPAD_BUTTON_RIGHT_STICK, "Gamepad_RightThumbstick"},
		{SDL_GAMEPAD_BUTTON_DPAD_LEFT, "Gamepad_DPad_Left"}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, "Gamepad_DPad_Down"}};
	for (const auto& [Button, Name] : Buttons)
	{
		INFO(Name);
		Pad.Press(Button, true);
		Plugged.Tell(Controllers, {Pad.Id});
		CHECK(HeldOf(Keys) == std::vector<std::string>{Name});
		Pad.Press(Button, false);
		Plugged.Tell(Controllers, {Pad.Id});
		CHECK(HeldOf(Keys).empty());
	}

	// A stick a little off its middle holds nothing, and up is up.
	Pad.Move(SDL_GAMEPAD_AXIS_LEFTY, -6000);
	Plugged.Tell(Controllers, {Pad.Id});
	CHECK(HeldOf(Keys).empty());
	Pad.Move(SDL_GAMEPAD_AXIS_LEFTY, -30000);
	Pad.Move(SDL_GAMEPAD_AXIS_LEFTX, 30000);
	Plugged.Tell(Controllers, {Pad.Id});
	CHECK(HeldOf(Keys) == std::vector<std::string>{"Gamepad_LeftStick_Right", "Gamepad_LeftStick_Up"});
	Pad.Move(SDL_GAMEPAD_AXIS_LEFTY, 0);
	Pad.Move(SDL_GAMEPAD_AXIS_LEFTX, 0);
	// A virtual trigger's whole way is an axis' both halves.
	Pad.Move(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 20000);
	Plugged.Tell(Controllers, {Pad.Id});
	CHECK(HeldOf(Keys) == std::vector<std::string>{"Gamepad_RightTrigger"});
}

TEST_CASE("Each gamepad has a number of its own, which the next one takes when it is gone", "[Sdl]")
{
	FPlugged Plugged;
	FHeldKeys Keys;
	FControllers Controllers(Keys);
	FMadeUpGamepad First("DualSense Wireless Controller", 0x054c, 0x0ce6);
	const FMadeUpGamepad Second("Made Up");
	Plugged.Tell(Controllers, {First.Id, Second.Id});
	REQUIRE(Controllers.IsThere(1));
	CHECK(Controllers.KindOf(0) == EControllerKind::PlayStation);
	CHECK(Controllers.KindOf(1) == EControllerKind::Xbox);

	Second.Press(SDL_GAMEPAD_BUTTON_SOUTH, true);
	First.Press(SDL_GAMEPAD_BUTTON_WEST, true);
	Plugged.Tell(Controllers, {First.Id, Second.Id});
	{
		const FStepInput Input = Keys.Take(FControlBindings::Defaults(), true);
		CHECK(Input.HeldByController[0] == FStepInput::Bit(EAction::Fire));
		CHECK(Input.HeldByController[1] == FStepInput::Bit(EAction::Jump));
	}

	First.Unplug();
	Plugged.Tell(Controllers, {First.Id, Second.Id});
	CHECK_FALSE(Controllers.IsThere(0));
	{
		const FStepInput Input = Keys.Take(FControlBindings::Defaults(), true);
		CHECK(Input.HeldByController[0] == 0);
		CHECK(Input.HeldByController[1] == FStepInput::Bit(EAction::Jump));
		CHECK(Input.Lost.All == 1);
	}

	const FMadeUpGamepad Third("Nintendo Switch Pro Controller", 0x057e, 0x2009);
	Plugged.Tell(Controllers, {First.Id, Second.Id, Third.Id});
	CHECK(Controllers.IsThere(0));
	CHECK(Controllers.KindOf(0) == EControllerKind::Nintendo);
	CHECK(Keys.Take(FControlBindings::Defaults(), true).Lost.All == 0);
}

TEST_CASE("A direction that is held is repeated as the engine repeats it", "[Sdl]")
{
	FPlugged Plugged;
	FHeldKeys Keys;
	FControllers Controllers(Keys);
	const FMadeUpGamepad Pad("Made Up");
	Plugged.Tell(Controllers, {Pad.Id});
	const auto PressesAfter = [&](Uint64 Now)
	{
		Controllers.KeepUp(Now);
		return Keys.Take(FControlBindings::Defaults(), false).KeysPressed.size();
	};
	Pad.Press(SDL_GAMEPAD_BUTTON_DPAD_DOWN, true);
	Plugged.Tell(Controllers, {Pad.Id});
	const Uint64 Pressed = SDL_GetTicksNS();
	CHECK(PressesAfter(Pressed) == 1);
	CHECK(PressesAfter(Pressed + SDL_MS_TO_NS(150)) == 0);
	CHECK(PressesAfter(Pressed + SDL_MS_TO_NS(210)) == 1);
	CHECK(PressesAfter(Pressed + SDL_MS_TO_NS(300)) == 0);
	CHECK(PressesAfter(Pressed + SDL_MS_TO_NS(320)) == 1);
	Pad.Press(SDL_GAMEPAD_BUTTON_DPAD_DOWN, false);
	Plugged.Tell(Controllers, {Pad.Id});
	CHECK(PressesAfter(Pressed + SDL_MS_TO_NS(900)) == 0);
}

TEST_CASE("Each controller shakes by itself, and stops", "[Sdl]")
{
	FPlugged Plugged;
	FHeldKeys Keys;
	FControllers Controllers(Keys);
	const FMadeUpGamepad First("Made Up"), Second("Made Up");
	Plugged.Tell(Controllers, {First.Id, Second.Id});
	FRumbles Rumbles;
	Rumbles[1] = {.Small = 0.5f, .Large = 1.0f};
	Controllers.Shake(Rumbles);
	CHECK(First.Motors == FMadeUpGamepad::FMotors{0, 0});
	CHECK(Second.Motors == FMadeUpGamepad::FMotors{65535, 32768});
	Controllers.Shake({});
	CHECK(Second.Motors == FMadeUpGamepad::FMotors{0, 0});
}
