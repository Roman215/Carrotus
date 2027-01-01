#pragma once

#include "GameFiles.h"
#include "Jazz2/Picture/PlayPanel.h"
#include "KeptFiles.h"

namespace Carrotus::Jazz2
{
	/** The place of a level on the way that begins with First, counted from 1; 0 for one that does not follow. */
	int32 LevelsUntil(const FGameFolder& Folder, std::string First, std::string_view Wanted);

	/** Follows the way through the episodes' levels to one of them; the episode it is known to be of is asked first. */
	FPlaceInGame FindPlace(const FGameFiles& Files, const FKeptFiles& Kept, std::string_view Episode, std::string_view Level);
}
