#include "Input/RepeatedKeys.h"

#include "Input/HeldKeys.h"

#include <SDL3/SDL_timer.h>

namespace Carrotus::Sdl
{
	namespace
	{
		/** The engine's own times for a held button, first and then again and again. */
		constexpr Uint64 FirstRepeat = SDL_MS_TO_NS(200);
		constexpr Uint64 NextRepeats = SDL_MS_TO_NS(100);
	}

	void FRepeatedKeys::Press(std::string_view Key, int32 Controller, Uint64 Now)
	{
		Keys.Press(Key, Controller);
		Held.push_back({std::string(Key), Controller, Now + FirstRepeat});
	}

	void FRepeatedKeys::Release(std::string_view Key, int32 Controller)
	{
		Keys.Release(Key, Controller);
		std::erase_if(Held, [&](const FKey& Each) { return Each.Name == Key && Each.Controller == Controller; });
	}

	void FRepeatedKeys::Lose(int32 Controller)
	{
		Keys.Lose(Controller);
		std::erase_if(Held, [&](const FKey& Each) { return Each.Controller == Controller; });
	}

	void FRepeatedKeys::KeepUp(Uint64 Now)
	{
		for (FKey& Key : Held)
		{
			if (Key.Next <= Now)
			{
				Keys.Repeat(Key.Name, Key.Controller);
				Key.Next = Now + NextRepeats;
			}
		}
	}
}
