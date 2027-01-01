#pragma once

#include "Mods/Content.h"

#include <vector>

namespace Carrotus
{
	struct FInstalledEdition;
}

namespace Carrotus::Jazz2
{
	/** All that files can stand in for, as the player's copy has it. */
	CARROTUSCORE_API std::vector<Mods::FContentPart> ContentOf(const FInstalledEdition& Installed);
	/** What of it is one of the rabbits, by its number in FPlayer, for another to take its place: figure, voice, face and its pictures in the menus. */
	CARROTUSCORE_API std::vector<Mods::FContentPart> CharacterContent(const FInstalledEdition& Installed, int32 Character);
}
