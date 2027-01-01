#pragma once

#include "Jazz2/Picture/PlayPicture.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** The small picture without colours that a saved level is known again by, as FSavedLevel has it: of the latest step, and in a wide view of its middle. */
	std::vector<uint8> TakeSavedPicture(const FPlayPicture& Picture);
}
