#pragma once

#include "Input/Actions.h"
#include "Input/ControllerKinds.h"
#include "Input/ControllerSlots.h"
#include "Input/HidGamepads.h"
#include "Input/RepeatedKeys.h"
#include "Input/Rumble.h"
#include "Kit/Gamepads.h"

#include <SDL3/SDL_events.h>

#include <array>
#include <string_view>

namespace Carrotus
{
	class FHeldKeys;
}

namespace Carrotus::Sdl
{
	/** The name a gamepad's control has among the keys, which are the engine's. */
	std::string_view KeyOfControl(EGamepadControl Control);

	/** Every gamepad that is plugged in, by its number, and its controls among the keys as they are pressed. */
	class FControllers
	{
	public:
		/** They outlast it. */
		explicit FControllers(FHeldKeys& InKeys) : Keys(InKeys), Pressed(InKeys) {}

		/** True for what a gamepad has done. */
		bool HandleEvent(const SDL_Event& Event);
		/** Repeats what is held; Now is SDL's clock in nanoseconds. */
		void KeepUp(Uint64 Now) { Pressed.KeepUp(Now); }
		/** Called each frame. */
		void Shake(const FRumbles& Rumbles);

		bool IsThere(int32 Number) const { return Slots.DeviceOf(Number).has_value(); }
		/** Whose buttons one that is there has. */
		EControllerKind KindOf(int32 Number) const;

	private:
		struct FPad
		{
			FGamepadReading Reading;
			/** Its controls that are held. */
			uint32 Held = 0;
		};

		void Connect(const SDL_GamepadDeviceEvent& Event);
		void Disconnect(const SDL_GamepadDeviceEvent& Event);
		/** Presses and lets go what its reading says is held now and was not, or the other way around. */
		void Follow(int32 Number, Uint64 Now);

		FHeldKeys& Keys;
		FRepeatedKeys Pressed;
		SdlKit::FGamepads Opened;
		FControllerSlots Slots;
		std::array<FPad, ControllerCount> Pads{};
	};
}
