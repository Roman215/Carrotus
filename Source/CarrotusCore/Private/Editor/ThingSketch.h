#pragma once

#include "Editor/Drawing.h"
#include "Editor/Kit.h"
#include "Presentation/Frame.h"

#include <span>

namespace Carrotus::Editor
{
	/** Where in a frame of play a thing is to be found. */
	struct FSketchPlace
	{
		/** The frame's layer that things are in. */
		int32 Layer = 0;
		/** The cell it stands in. */
		FCell Cell;
		/** The sheet's first images are the level's tiles, which are no part of it. */
		int32 TileImages = 0;
	};

	/** What a frame shows around a cell, in the first of its colour sets; what is of another has the nearest there. */
	FKitPicture SketchThing(const FFrame& Frame, const FImageSheet& Sheet, const FSketchPlace& Place);

	/** A picture out of numbers of which those below 0 are nothing, without its empty edges. */
	FKitPicture MakeKitPicture(std::span<const int16> Pixels, int32 Width, int32 X, int32 Y);
}
