#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Jazz2
{
	/** A picture by itself, row by row in the numbers of its colours; 0 is clear. */
	struct FPlainPicture
	{
		int32 Width = 0;
		int32 Height = 0;
		/** Its left upper corner, from the place it is shown at. */
		int32 HotX = 0;
		int32 HotY = 0;
		std::vector<uint8> Pixels;
	};

	struct FAnimationSet;

	/** One of an animation's pictures; nothing for one that the set does not have. */
	FPlainPicture PlainPictureOf(const FAnimationSet& Set, int32 Animation, std::size_t Frame = 0);
}
