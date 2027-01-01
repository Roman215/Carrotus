#pragma once

#include "Mods/Content.h"

#include <vector>

namespace Carrotus
{
	struct FInstalledEdition;
}

namespace Carrotus::Jazz1
{
	/** All that files can stand in for, as the player's copy has it. */
	CARROTUSCORE_API std::vector<Mods::FContentPart> ContentOf(const FInstalledEdition& Installed);
	/** What of it is Jazz, for another to take his place: himself, his face, his pictures on the page of difficulties and in the bonus stages, and his voice. */
	CARROTUSCORE_API std::vector<Mods::FContentPart> CharacterContent(const FInstalledEdition& Installed);
}
