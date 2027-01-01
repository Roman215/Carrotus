#pragma once

#include "Editor/ThingShelf.h"

#include <span>

namespace Carrotus::Jazz2
{
	struct FGameFiles;
}

namespace Carrotus::Editor
{
	/**
	 * What of the second game levels of the first can have, as it looks there: all of it, or only things of these numbers. They stand in
	 * a level of their own game to be looked at.
	 */
	std::vector<FThingShelf::FEntry> EntriesOf(const Jazz2::FGameFiles& Stock, const Episodes::FGameLevel& Stage, std::span<const int32> Only = {});
}
