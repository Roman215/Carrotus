#include "Input/Controllers.h"

#include "Input/HeldKeys.h"

#include <SDL3/SDL_log.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <optional>

namespace Carrotus::Sdl
{
	namespace
	{
		/** A gamepad's buttons by their places. The touch pad's click does what the button beside it does: it is the easier one to find. */
		std::optional<EGamepadControl> ControlOf(Uint8 Button)
		{
			switch (Button)
			{
			case SDL_GAMEPAD_BUTTON_SOUTH: return EGamepadControl::FaceBottom;
			case SDL_GAMEPAD_BUTTON_EAST: return EGamepadControl::FaceRight;
			case SDL_GAMEPAD_BUTTON_WEST: return EGamepadControl::FaceLeft;
			case SDL_GAMEPAD_BUTTON_NORTH: return EGamepadControl::FaceTop;
			case SDL_GAMEPAD_BUTTON_LEFT_SHOULDER: return EGamepadControl::LeftShoulder;
			case SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER: return EGamepadControl::RightShoulder;
			case SDL_GAMEPAD_BUTTON_START: return EGamepadControl::SpecialRight;
			case SDL_GAMEPAD_BUTTON_BACK:
			case SDL_GAMEPAD_BUTTON_TOUCHPAD: return EGamepadControl::SpecialLeft;
			case SDL_GAMEPAD_BUTTON_LEFT_STICK: return EGamepadControl::LeftThumb;
			case SDL_GAMEPAD_BUTTON_RIGHT_STICK: return EGamepadControl::RightThumb;
			case SDL_GAMEPAD_BUTTON_DPAD_UP: return EGamepadControl::DPadUp;
			case SDL_GAMEPAD_BUTTON_DPAD_DOWN: return EGamepadControl::DPadDown;
			case SDL_GAMEPAD_BUTTON_DPAD_LEFT: return EGamepadControl::DPadLeft;
			case SDL_GAMEPAD_BUTTON_DPAD_RIGHT: return EGamepadControl::DPadRight;
			default: return std::nullopt;
			}
		}

		/** SDL's sticks grow to the right and down. */
		void MoveAxis(FGamepadReading& Reading, Uint8 Axis, Sint16 Value)
		{
			const float Along = std::max(static_cast<float>(Value) / 32767.0f, -1.0f);
			switch (Axis)
			{
			case SDL_GAMEPAD_AXIS_LEFTX: Reading.LeftX = Along; break;
			case SDL_GAMEPAD_AXIS_LEFTY: Reading.LeftY = -Along; break;
			case SDL_GAMEPAD_AXIS_RIGHTX: Reading.RightX = Along; break;
			case SDL_GAMEPAD_AXIS_RIGHTY: Reading.RightY = -Along; break;
			case SDL_GAMEPAD_AXIS_LEFT_TRIGGER: Reading.LeftTrigger = Along; break;
			case SDL_GAMEPAD_AXIS_RIGHT_TRIGGER: Reading.RightTrigger = Along; break;
			default: break;
			}
		}

		Uint16 MotorStrength(float Strength) { return static_cast<Uint16>(std::clamp(Strength, 0.0f, 1.0f) * 65535.0f + 0.5f); }

		const char* NameOf(SDL_Gamepad* Gamepad)
		{
			const char* const Name = SDL_GetGamepadName(Gamepad);
			return Name != nullptr ? Name : "a gamepad without a name";
		}
	}

	std::string_view KeyOfControl(EGamepadControl Control)
	{
		static constexpr std::array<std::string_view, GamepadControlCount> Names{"Gamepad_FaceButton_Bottom", "Gamepad_FaceButton_Right", "Gamepad_FaceButton_Left",
			"Gamepad_FaceButton_Top", "Gamepad_LeftShoulder", "Gamepad_RightShoulder", "Gamepad_Special_Right", "Gamepad_Special_Left", "Gamepad_LeftThumbstick",
			"Gamepad_RightThumbstick", "Gamepad_LeftTrigger", "Gamepad_RightTrigger", "Gamepad_DPad_Up", "Gamepad_DPad_Down", "Gamepad_DPad_Left", "Gamepad_DPad_Right",
			"Gamepad_LeftStick_Up", "Gamepad_LeftStick_Down", "Gamepad_LeftStick_Left", "Gamepad_LeftStick_Right", "Gamepad_RightStick_Up", "Gamepad_RightStick_Down",
			"Gamepad_RightStick_Left", "Gamepad_RightStick_Right"};
		return Names[static_cast<std::size_t>(Control)];
	}

	bool FControllers::HandleEvent(const SDL_Event& Event)
	{
		switch (Event.type)
		{
		case SDL_EVENT_GAMEPAD_ADDED:
			Connect(Event.gdevice);
			return true;
		case SDL_EVENT_GAMEPAD_REMOVED:
			Disconnect(Event.gdevice);
			return true;
		case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
		case SDL_EVENT_GAMEPAD_BUTTON_UP:
		{
			const std::optional<EGamepadControl> Control = ControlOf(Event.gbutton.button);
			if (const std::optional<int32> Number = Slots.NumberOf(static_cast<int32>(Event.gbutton.which)); Number && Control)
			{
				uint32& Buttons = Pads[static_cast<std::size_t>(*Number)].Reading.Buttons;
				Buttons = Event.gbutton.down ? Buttons | GamepadControlBit(*Control) : Buttons & ~GamepadControlBit(*Control);
				Follow(*Number, SDL_GetTicksNS());
			}
			return true;
		}
		case SDL_EVENT_GAMEPAD_AXIS_MOTION:
			if (const std::optional<int32> Number = Slots.NumberOf(static_cast<int32>(Event.gaxis.which)))
			{
				MoveAxis(Pads[static_cast<std::size_t>(*Number)].Reading, Event.gaxis.axis, Event.gaxis.value);
				Follow(*Number, SDL_GetTicksNS());
			}
			return true;
		default:
			return false;
		}
	}

	void FControllers::Connect(const SDL_GamepadDeviceEvent& Event)
	{
		SDL_Gamepad* const Gamepad = Opened.Open(Event);
		const std::optional<int32> Number = Gamepad != nullptr ? Slots.Connect(static_cast<int32>(Event.which)) : std::nullopt;
		if (Number)
		{
			SDL_Log("Controller %d is %s.", *Number + 1, NameOf(Gamepad));
			Pads[static_cast<std::size_t>(*Number)] = {};
			Keys.Find(*Number);
		}
	}

	void FControllers::Disconnect(const SDL_GamepadDeviceEvent& Event)
	{
		Opened.Close(Event);
		if (const std::optional<int32> Number = Slots.Disconnect(static_cast<int32>(Event.which)))
		{
			SDL_Log("Controller %d is gone.", *Number + 1);
			Pads[static_cast<std::size_t>(*Number)] = {};
			Pressed.Lose(*Number);
		}
	}

	void FControllers::Follow(int32 Number, Uint64 Now)
	{
		FPad& Pad = Pads[static_cast<std::size_t>(Number)];
		const uint32 HeldNow = HeldGamepadControls(Pad.Reading);
		for (int32 Index = 0; Index < GamepadControlCount; ++Index)
		{
			const auto Control = static_cast<EGamepadControl>(Index);
			const bool bIs = (HeldNow & GamepadControlBit(Control)) != 0, bWas = (Pad.Held & GamepadControlBit(Control)) != 0;
			if (bIs && !bWas)
			{
				Pressed.Press(KeyOfControl(Control), Number, Now);
			}
			else if (!bIs && bWas)
			{
				Pressed.Release(KeyOfControl(Control), Number);
			}
		}
		Pad.Held = HeldNow;
	}

	void FControllers::Shake(const FRumbles& Rumbles)
	{
		for (int32 Number = 0; Number < ControllerCount; ++Number)
		{
			if (const std::optional<int32> Device = Slots.DeviceOf(Number))
			{
				const FRumble& Rumble = Rumbles[static_cast<std::size_t>(Number)];
				Opened.Shake(static_cast<SDL_JoystickID>(*Device), MotorStrength(Rumble.Large), MotorStrength(Rumble.Small));
			}
		}
	}

	EControllerKind FControllers::KindOf(int32 Number) const
	{
		const std::optional<int32> Device = Slots.DeviceOf(Number);
		SDL_Gamepad* const Gamepad = Device ? Opened.Find(static_cast<SDL_JoystickID>(*Device)) : nullptr;
		if (Gamepad == nullptr)
		{
			return EControllerKind::Xbox;
		}
		switch (SDL_GetGamepadType(Gamepad))
		{
		case SDL_GAMEPAD_TYPE_PS3:
		case SDL_GAMEPAD_TYPE_PS4:
		case SDL_GAMEPAD_TYPE_PS5: return EControllerKind::PlayStation;
		case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_PRO:
		case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_LEFT:
		case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT:
		case SDL_GAMEPAD_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: return EControllerKind::Nintendo;
		default: return KindOfController(NameOf(Gamepad));
		}
	}
}
