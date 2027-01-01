#pragma once

#include "Editor/Kit.h"
#include "Episodes/ThingSource.h"
#include "Jazz1/Formats/Level.h"

#include <memory>
#include <string>
#include <vector>

namespace Carrotus::Editor
{
	/** What levels have that others can be brought, in the colours it has at home. */
	struct FThingShelf
	{
		struct FEntry
		{
			/** The second game's by the numbers that levels of the first have for them, others by those of their own level. */
			std::shared_ptr<const FThingKind> Kind;
			Episodes::FThingSource Source;
			/** The first game's alone. */
			Jazz1::FEvent Event;

			bool IsOfSecondGame() const { return Episodes::IsOfSecondGame(Kind->Number); }
		};
		/** Whose it is. */
		std::string Name;
		/** By their groups. */
		std::vector<FEntry> Entries;
	};
}
