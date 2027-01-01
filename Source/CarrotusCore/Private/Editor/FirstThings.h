#pragma once

#include "Editor/Kit.h"
#include "Jazz1/Formats/Level.h"

#include <vector>

namespace Carrotus::Editor
{
	/** The things a level of the first game has in its table, by name. Their pictures are still to come. */
	std::vector<FThingKind> NameThings(const Jazz1::FLevel& Level);
}
