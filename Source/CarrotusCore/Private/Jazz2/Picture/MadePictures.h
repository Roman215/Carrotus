#pragma once

#include "Jazz2/Picture/PictureColours.h"
#include "Jazz2/Picture/PlayImages.h"
#include "Jazz2/Play/PlayOutput.h"

namespace Carrotus::Jazz2
{
	/** A picture that a step makes for itself, and where its corner lies from the thing's place. */
	struct FMadePicture
	{
		FSheetPicture Picture;
		int32 X = 0;
		int32 Y = 0;

		bool IsThere() const { return Picture.Image != FFrameItem::None; }
	};

	/** Turned to the left by Turn of 256 and shrunk by Size, of which 64 is as it is. */
	FMadePicture MakeTurned(const FAnimationBank& Bank, FPlayImages& Images, int32 Frame, int32 Turn, int32 Size);
	/** How much longer something is made than it is. */
	struct FStretch
	{
		int32 Times = 1;
		int32 Of = 1;

		int32 operator()(int32 Length) const { return Length * Times / Of; }
	};
	struct FStretchedPixels
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
	};
	/** A picture of a sheet that long and high, with what is clear in it left as clear. Nothing of it where there is none. */
	FStretchedPixels StretchPixels(const FImageSheet& Sheet, const FSheetPicture& Picture, const FLoadedFrame& Frame, FStretch Across, FStretch Down);
	FMadePicture MakeStretched(const FAnimationBank& Bank, FPlayImages& Images, int32 Frame, FStretch Across, FStretch Down);
	/** Size 32 is as it is. */
	FMadePicture MakeScaled(const FAnimationBank& Bank, FPlayImages& Images, int32 Frame, int32 Size);
	/** How bright a thing is under its ice, blurred: the numbers are for EColours::Ice. */
	FMadePicture MakeFrozen(const FAnimationBank& Bank, FPlayImages& Images, const FColourSet& Colours, int32 Frame, bool bMirrored);
}
