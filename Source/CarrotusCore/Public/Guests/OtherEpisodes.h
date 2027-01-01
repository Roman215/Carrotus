#pragma once

#include "Shell/GameEntry.h"
#include "Shell/ShellHost.h"

#include <vector>

namespace Carrotus
{
	/** The episodes of all other games the player has, in the order of the games; none of one that cannot be read. */
	CARROTUSCORE_API std::vector<FOtherEpisode> ReadOtherEpisodes(const IShellHost& Host);

	/** What players have made for one of the two games, from levels of any game the player has: as it is now. */
	CARROTUSCORE_API std::vector<FOtherEpisode> ReadMoreEpisodes(const IShellHost& Host, EGame Menus);
}
