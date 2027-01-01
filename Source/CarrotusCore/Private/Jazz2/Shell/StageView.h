#pragma once

#include "Jazz2/Picture/PlayPicture.h"
#include "Presentation/ColouredPicture.h"

#include <optional>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/**
	 * What the first player sees of a level, smaller and in the shape of the original's screen: out of its latest picture, around
	 * a column of the level, and without what lies in front of the level.
	 */
	FColouredPicture TakeStageView(const FPlayWorld& World, const FPlayPicture& Picture, int32 AroundX);

	std::vector<uint8> WriteStageView(const FColouredPicture& View);
	/** Nothing where it is none. */
	std::optional<FColouredPicture> ReadStageView(std::span<const uint8> Bytes);
}
