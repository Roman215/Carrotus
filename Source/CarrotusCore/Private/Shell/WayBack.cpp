#include "WayBack.h"

#include "Editor/Desk.h"
#include "Episodes/EpisodeWays.h"

#include <algorithm>

namespace Carrotus
{
	FGameEntry AfterVisit(const FVisit& Visit)
	{
		if (Visit.Desk != nullptr)
		{
			return {.Game = Visit.Desk->Home, .bToMenus = true, .Editor = FEditorEntry{Visit.Desk->Home, Visit.Desk}};
		}
		return {.Game = Visit.Home, .bToMenus = true};
	}

	bool IsOneLevel(const FVisit& Visit)
	{
		return Visit.Desk != nullptr && !Episodes::LevelIn(Visit.Episode).empty();
	}

	std::optional<FWayBack> FWayBack::Of(const FGameEntry& Entry)
	{
		return Entry.Visit && Entry.Visit->Desk != nullptr ? std::optional(FWayBack(AfterVisit(*Entry.Visit))) : std::nullopt;
	}

	std::optional<FGameEntry> FWayBack::Step(const FStepInput& Input)
	{
		constexpr std::string_view Key = "F5";
		if (bLetGo && std::ranges::find(Input.KeysPressed, Key) != Input.KeysPressed.end())
		{
			return Home;
		}
		bLetGo = bLetGo || std::ranges::find(Input.KeysHeld, Key) == Input.KeysHeld.end();
		return std::nullopt;
	}
}
