#pragma once

#include "Presentation/ColouredPicture.h"
#include "Presentation/Frame.h"
#include "Presentation/ImageSheet.h"

#include <span>

namespace Carrotus
{
	/** A screen that is drawn pixel by pixel, shown as a frame with a single image. */
	class FCanvasScreen
	{
	public:
		/** Shows a picture, given row by row, in the middle of a screen that may be wider. */
		CARROTUSCORE_API void Show(std::span<const uint8> Pixels, int32 Width, int32 Height, int32 ScreenWidth);
		void SetColours(const FColourSet& Colours) { Shown.Colours.front() = Colours; }
		/** Puts another over what is shown, with its corner at a pixel of that and in so many of 256 parts of its light. */
		CARROTUSCORE_API void PutOver(const FColouredPicture& Picture, int32 X, int32 Y, int32 Light, FInk Ink = {});

		const FFrame& Frame() const { return Shown; }
		const FImageSheet& Sheet() const { return Image; }
		/** A picture of another size begins another sheet: how many there have been. */
		uint32 SheetCount() const { return Sheets; }

	private:
		FFrame Shown;
		FImageSheet Image;
		int32 ImageWidth = 0;
		/** For those that are put over it: this step's in their order, then others from before. */
		std::vector<int32> ImagesOver;
		uint32 Sheets = 0;
	};
}
