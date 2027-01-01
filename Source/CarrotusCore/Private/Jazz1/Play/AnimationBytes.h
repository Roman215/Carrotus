#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** A picture of an animation taken by a frame that nobody checked. */
	struct FLoosePicture
	{
		uint16 Sprite = 0;
		int8 Column = 0;
		int8 Row = 0;
	};

	/**
	 * What an animation holds for a frame, even one it does not have: the original reads on in its table of animations
	 * then, and things stand where those bytes say.
	 */
	FLoosePicture LoosePicture(const FPlayContext& C, int32 Animation, int32 Frame);
}
