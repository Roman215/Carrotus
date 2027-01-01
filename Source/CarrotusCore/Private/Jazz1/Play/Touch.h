#pragma once

#include "Jazz1/Play/PlayContext.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	/** The place of a counter in an animation's pictures. */
	inline std::size_t FrameOf(const FAnimation& Animation, int32 Counter)
	{
		return static_cast<std::size_t>(std::max(Counter, 0) % Animation.FrameCount);
	}

	/** Whether a sprite, a shot for one, meets a figure where that one shows itself. */
	bool SpriteTouchesFigure(const FPlayContext& C, int32 Y, int32 Column, int32 Sprite, int32 Frame, int32 FigureY, int32 FigureColumn, int32 Animation);

	struct FBox
	{
		int16 Left = 0;
		int16 Top = 0;
		int16 Right = 0;
		int16 Bottom = 0;
	};

	/** The player's box, a column narrower on both sides than its picture. The blow of a guest reaches a little further. */
	FBox PlayerBox(const FPlayContext& C);
	bool BoxTouchesObject(const FPlayContext& C, const FBox& Box, int32 Frame, int32 ObjectY, int32 ObjectColumn, int32 Animation);
}
