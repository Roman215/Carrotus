#pragma once

#include "Shell/ShellHost.h"

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Editor
{
	inline constexpr std::array<std::string_view, 4> DifficultyNames{"Easy", "Medium", "Hard", "Turbo"};

	/** Everybody a level can be tried as: the rabbits of the games there are, and the player's own characters. */
	std::vector<FVisitor> AllPlayers(const IShellHost& Host);
	std::string NameOfPlayer(const IShellHost& Host, const FVisitor& Who);
}
