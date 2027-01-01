#pragma once

#include "Foundation/Types.h"
#include "Input/Actions.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	/**
	 * For trying things out: keys pressed at set times, written "ms:Key,ms:+Key,ms:-Key,ms:'TEXT": tapped, pressed, let go, and typed letters, <
	 * for Backspace, and @640x360 for where the mouse goes, each so many milliseconds after the one before. A number and a dot before a
	 * key are for another controller than the first: 2.Gamepad_DPad_Left.
	 */
	class FKeyScript
	{
	public:
		struct FPress
		{
			/** In milliseconds from the start. */
			int32 At = 0;
			std::string Key;
			int32 Controller = 0;
			bool bDown = false;
			/** Letters instead of a key. */
			std::string Typed;
			/** Without either, where the mouse goes. */
			FPointerPlace Place;
		};

		/** Nothing for a text that is no script. */
		CARROTUSCORE_API static std::optional<FKeyScript> Parse(std::string_view Text);

		std::span<const FPress> All() const { return Presses; }
		/** What is due by a time and was not before. It holds as long as the script. */
		CARROTUSCORE_API std::span<const FPress> TakeDue(double Seconds);

	private:
		std::vector<FPress> Presses;
		std::size_t Next = 0;
	};
}
