#pragma once

#include "Foundation/Types.h"

#include <array>
#include <cstddef>
#include <optional>

namespace Carrotus
{
	/** How soon a held key fires the first game's weapons again. Without it they take a press for each shot, until something for fast fire is found. */
	enum class EAutoFire : uint8
	{
		Off,
		/** Like the second game's weapons before anything for fast fire is found. */
		SecondGame,
		/** Like the first game's own after the first thing for fast fire. */
		Fast,
		/** And after the last one. */
		Rapid,
	};

	/** For how many steps the next shot waits; nothing where it takes a press. */
	constexpr std::optional<int32> WaitOf(EAutoFire Rate)
	{
		constexpr std::array<int32, 4> Waits{0, 0x23, 0x0f, 6};
		return Rate == EAutoFire::Off ? std::nullopt : std::optional<int32>(Waits[static_cast<std::size_t>(Rate)]);
	}
}
