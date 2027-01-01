#pragma once

#include "Jazz1/Formats/Scene.h"

namespace Carrotus::Jazz1
{
	/** Finds the frames of the animation that begins at Start; none where it is damaged. */
	FSceneAnimation ReadSceneAnimation(std::span<const uint8> Bytes, std::size_t Start);
}
