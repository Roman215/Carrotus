#pragma once

#include "Episodes/LevelBuild.h"

#include <set>

namespace Carrotus::Episodes
{
	/**
	 * Takes the first game's things out of the events of a level of the second, and gives it a part of that game in which they live.
	 * How many cells stay empty, as what they name cannot be there or is of a game the player does not have.
	 */
	int32 LendFirstThings(const FThingSources& Sources, const FOtherEditions& Others, Jazz2::FLevelFile& Level);
	/** Those of them that a level of the second game can have together. */
	std::set<uint32> FindRoomForFirstThings(const FThingSources& Sources, const FOtherEditions& Others);
}
