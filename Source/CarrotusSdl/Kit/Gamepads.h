#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gamepad.h>

#include <vector>

namespace SdlKit
{
	/** Every gamepad plugged in, held open while it is. */
	class FGamepads
	{
	public:
		FGamepads() = default;
		~FGamepads();
		FGamepads(const FGamepads&) = delete;
		FGamepads& operator=(const FGamepads&) = delete;

		/** Opens the gamepad of an SDL_EVENT_GAMEPAD_ADDED; null when it cannot be, or is open. */
		SDL_Gamepad* Open(const SDL_GamepadDeviceEvent& Event);
		/** Closes the gamepad of an SDL_EVENT_GAMEPAD_REMOVED. */
		void Close(const SDL_GamepadDeviceEvent& Event);

		/** One that is open; null for any other. */
		SDL_Gamepad* Find(SDL_JoystickID Which) const;
		/** Runs the large and the small motor of an open gamepad with a strength; called each frame, so that none runs on should the program stand
		 * still. */
		void Shake(SDL_JoystickID Which, Uint16 Large, Uint16 Small);

	private:
		struct FOpen
		{
			SDL_Gamepad* Gamepad = nullptr;
			SDL_JoystickID Id = 0;
			bool bRuns = false;
		};

		std::vector<FOpen> Opened;
	};
}
