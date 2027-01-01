#pragma once

#include "Foundation/Types.h"

#include <SDL3/SDL_stdinc.h>

#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	class FHeldKeys;
}

namespace Carrotus::Sdl
{
	/** Keys that no keyboard repeats while they are held, but the engine does in the Unreal version; the times are SDL's, in nanoseconds. */
	class FRepeatedKeys
	{
	public:
		/** They outlast it. */
		explicit FRepeatedKeys(FHeldKeys& InKeys) : Keys(InKeys) {}

		void Press(std::string_view Key, int32 Controller, Uint64 Now);
		void Release(std::string_view Key, int32 Controller);
		/** A controller is gone, and its keys with it. */
		void Lose(int32 Controller);
		/** Repeats what is due. */
		void KeepUp(Uint64 Now);

	private:
		struct FKey
		{
			std::string Name;
			int32 Controller = 0;
			Uint64 Next = 0;
		};

		FHeldKeys& Keys;
		std::vector<FKey> Held;
	};
}
