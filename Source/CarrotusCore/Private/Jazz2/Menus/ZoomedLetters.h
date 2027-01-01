#pragma once

#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Picture/DrawContext.h"

namespace Carrotus::Jazz2
{
	/** Makes an item what its picture's shadow is: half of what is below. */
	void CastShadow(const FDrawContext& C, FFrameItem& Item);
	/** A letter and its shadow, larger or smaller, its edges smoothed; Zoom is 256 for one as it is. X and Y are where its corner is. */
	void DrawZoomedLetter(const FDrawContext& C, const FWrittenLetter& Letter, int32 X, int32 Y, int32 Zoom);
	/** The same into a picture itself, by the letter's number, the darker the brighter it is, without a shadow. */
	void PutInk(const FDrawContext& C, int32 Number, FScreenPicture& Picture, int32 X, int32 Y, int32 Zoom);
}
