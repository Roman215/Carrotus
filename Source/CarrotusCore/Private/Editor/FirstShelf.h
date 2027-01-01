#pragma once

#include "Editor/FirstKit.h"
#include "Editor/ThingShelf.h"

#include <functional>

namespace Carrotus::Editor
{
	/** Which of a level's things are asked for, by their numbers. */
	using FAskThing = std::function<bool(const Jazz1::FLevel& Level, int32 Number)>;

	/** Looks at those things of a level that others can be brought, and puts them behind the entries there are. */
	void AddEntries(const FFirstStock& Stock, const Episodes::FGameLevel& From, const FAskThing& Asks, std::vector<FThingShelf::FEntry>& Entries);

	/** All that is in the tables of some levels, each thing once. */
	std::vector<FThingShelf::FEntry> EntriesOf(const FFirstStock& Stock, const std::vector<Episodes::FGameLevel>& Levels);
}
