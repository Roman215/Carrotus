#pragma once

#include "Shell/ShellHost.h"

#include <vector>

namespace Carrotus
{
	/** Those of all other games the player has in which somebody has saved, in the order of the games. */
	CARROTUSCORE_API std::vector<EEdition> GamesWithSaves(const IShellHost& Host);
}
