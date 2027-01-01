#pragma once

#include "Support/ScratchFolder.h"
#include "Support/XorShift32.h"

#include <array>
#include <string>
#include <string_view>

namespace Carrotus::Tests
{
	/** Levels of either game that come early in it. */
	inline constexpr std::array<std::string_view, 5> FirstModels{"jazz1/level0.000", "jazz1/level0.002", "jazz1/level1.000", "jazz1/level0.003", "jazz1/level0.012"};
	inline constexpr std::array<std::string_view, 4> SecondModels{"jazz2/castle1.j2l", "jazz2/carrot1.j2l", "jazz2/diam1.j2l", "jazz2/castle1n.j2l"};

	/** An episode with two levels that take after Model: "one", strewn with things of both games of which some make no sense, and "two", an empty one. */
	void WriteStrewn(const FScratchFolder& Files, const std::string& Key, std::string_view Model, FXorShift32& Dice);
}
