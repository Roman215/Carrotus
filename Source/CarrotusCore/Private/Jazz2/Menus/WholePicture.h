#pragma once

#include "MenuStage.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The colours of a picture's pixels, their red, green and blue each by itself. */
	struct FColourParts
	{
		int32 Width = 0;
		int32 Height = 0;
		std::array<std::vector<uint8>, 3> Planes;
	};
	/** Adds them to what is there. */
	void PutParts(const FDrawContext& C, const FColourParts& Parts, int32 X, int32 Y);

	/** Puts a picture into the upper left corner, a pixel for a pixel. */
	void PutPicture(const FDrawContext& C, const FScreenPicture& Picture);

	/** A picture in colours of its own that has the screen for itself: as high as that is, with black beside it. */
	class FWholePicture
	{
	public:
		FWholePicture() = default;
		explicit FWholePicture(const FScreenPicture& Picture) { Set(Picture.Width, Picture.Height, Picture.Pixels, Picture.Colours); }

		void Set(int32 InWidth, int32 InHeight, std::span<const uint8> InPixels, const FColourSet& InColours);

		/** As large as the stage has room for it, each pixel mixed of those it lies between. */
		const FColourParts& FitTo(const FMenuStage& Stage);
		/** The left edge on the stage's page. */
		int32 LeftOn(const FMenuStage& Stage) const { return (Stage.Width() - Fitted.Width) / 2; }

		/**
		 * Begins the stage's next picture with this one; what lies over it can be drawn until EndPlain. It turns to white above the
		 * light it was painted in, and to black below.
		 */
		void Begin(FMenuStage& Stage, int32 Light = FFrameLight::Full);

	private:
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
		FColourSet Own{};
		FColourParts Fitted;
		bool bIsFitted = false;
		std::optional<FPictureColours> OnStage;
	};
}
