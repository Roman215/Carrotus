#include "Jazz1/Picture/PictureContext.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Where a view stands that has as much more on the one side of the original's as on the other, but for the level's ends. */
		int32 StartOfView(int32 OfCamera, int32 Extra, int32 View, int32 Level)
		{
			return Extra == 0 ? OfCamera : std::clamp(OfCamera - Extra / 2, 0, Level - View);
		}
	}

	int32 FPictureContext::ViewLeft() const
	{
		return StartOfView(State.Camera.X, World.ViewWidth - PictureWidth, World.ViewWidth, LevelColumns * FBlocks::Size);
	}

	int32 FPictureContext::ViewTop() const
	{
		return StartOfView(State.Camera.Y, World.ViewHeight - PlayHeight, World.ViewHeight, LevelRows * FBlocks::Size);
	}

	FColourView FPictureContext::ColourView() const
	{
		return {ScreenCorner().X, ViewTop() + (World.ViewHeight - PlayHeight) / 2, ViewTop(), RowsInSight()};
	}
}
