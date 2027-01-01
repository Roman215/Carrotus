#pragma once

#include "Editor/Kit.h"

#include <array>
#include <string_view>
#include <vector>

namespace Carrotus::Editor
{
	/** What can be said of every one of them, before what is each one's own. */
	inline constexpr std::array<std::string_view, 2> CommonNumbers{"Is There", "Lit"};

	/**
	 * The things of the second game as the list says that its own level editor came with: their names, their kinds, and what can be said
	 * of each. Without a list they have their numbers for names.
	 */
	std::vector<FThingKind> ReadThingList(std::string_view List);
}
