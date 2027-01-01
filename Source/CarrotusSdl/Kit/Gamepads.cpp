#include "Kit/Gamepads.h"

#include <algorithm>

namespace SdlKit
{
	namespace
	{
		/** A motor runs this long after the last frame that has it running. */
		constexpr Uint32 MotorMilliseconds = 500;
	}

	FGamepads::~FGamepads()
	{
		for (const FOpen& Open : Opened)
		{
			SDL_CloseGamepad(Open.Gamepad);
		}
	}

	SDL_Gamepad* FGamepads::Open(const SDL_GamepadDeviceEvent& Event)
	{
		if (std::any_of(Opened.begin(), Opened.end(), [&Event](const FOpen& Open) { return Open.Id == Event.which; }))
		{
			return nullptr;
		}
		SDL_Gamepad* Gamepad = SDL_OpenGamepad(Event.which);
		if (Gamepad != nullptr)
		{
			Opened.push_back({Gamepad, Event.which});
		}
		return Gamepad;
	}

	void FGamepads::Close(const SDL_GamepadDeviceEvent& Event)
	{
		const auto Gone = std::find_if(Opened.begin(), Opened.end(), [&Event](const FOpen& Open) { return Open.Id == Event.which; });
		if (Gone != Opened.end())
		{
			SDL_CloseGamepad(Gone->Gamepad);
			Opened.erase(Gone);
		}
	}

	SDL_Gamepad* FGamepads::Find(SDL_JoystickID Which) const
	{
		const auto Open = std::find_if(Opened.begin(), Opened.end(), [Which](const FOpen& Each) { return Each.Id == Which; });
		return Open != Opened.end() ? Open->Gamepad : nullptr;
	}

	void FGamepads::Shake(SDL_JoystickID Which, Uint16 Large, Uint16 Small)
	{
		const auto Open = std::find_if(Opened.begin(), Opened.end(), [Which](const FOpen& Each) { return Each.Id == Which; });
		if (Open == Opened.end())
		{
			return;
		}
		const bool bRuns = Large != 0 || Small != 0;
		if (bRuns || Open->bRuns)
		{
			// The low-frequency motor is the large one of the two.
			SDL_RumbleGamepad(Open->Gamepad, Large, Small, MotorMilliseconds);
		}
		Open->bRuns = bRuns;
	}
}
