#pragma once

#include "Foundation/Types.h"

#include <cstddef>
#include <string_view>

namespace Carrotus::Jazz2
{
	/** What one of a set's animations shows, for its file's name; empty for most of those that are no rabbit's. */
	std::string_view TitleOfPicture(int32 Set, std::size_t Animation);
	/** When one of a rabbit's sounds is heard; empty for one that the game never plays, and for all others. */
	std::string_view TitleOfSound(int32 Set, std::size_t Number);
}
