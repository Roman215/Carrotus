#pragma once

#include "Jazz1/Picture/PlayPicture.h"

#include <memory>

namespace Carrotus::Jazz1
{
	/** The level around the first player as the latest step shows it, without panel and words, as large as a saved game has it. */
	std::shared_ptr<const FColouredPicture> TakeMomentPicture(const FPlayPicture& Picture, const FPlayWorld& World, const FPlayer& Player);
}
