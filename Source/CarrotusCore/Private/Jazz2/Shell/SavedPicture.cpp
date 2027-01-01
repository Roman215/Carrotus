#include "SavedPicture.h"

#include "Jazz2/Picture/Compass.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Presentation/FrameRaster.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	std::vector<uint8> TakeSavedPicture(const FPlayPicture& Picture)
	{
		constexpr int32 PartsOfPixel = 16;
		constexpr FPixelScale AsMade{};
		FFrame Frame = Picture.Latest();
		// Neither what has pixels of its own size has a place in a picture of the level's, nor what tells the way.
		for (std::size_t Index = 0; Index < Frame.Items.size(); ++Index)
		{
			FFrameItem& Item = Frame.Items[Index];
			if (FCompass::HasMade(Item) || (Index >= Frame.FrontFrom && Frame.Layers[Item.Layer].HasOwnScale()))
			{
				Item.Hide();
			}
		}
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Picture.Sheet(), AsMade);
		FHighColourRaster Raster;
		DrawFrame(Layout, Frame, Picture.Sheet(), AsMade, Raster);

		// The level alone, without a panel below it.
		const int32 Height = std::min(Raster.Height, Picture.RowsOfLevel());
		const int32 Width = std::min(Raster.Width, Height * 4 / 3);
		const int32 Left = (Raster.Width - Width) / 2;
		const int32 StepX = (Width << PartsOfPixel) / FSavedLevel::PictureWidth;
		const int32 StepY = (Height << PartsOfPixel) / FSavedLevel::PictureHeight;
		std::vector<uint8> Small;
		Small.reserve(static_cast<std::size_t>(FSavedLevel::PictureWidth) * static_cast<std::size_t>(FSavedLevel::PictureHeight));
		for (int32 Row = 0; Row < FSavedLevel::PictureHeight; ++Row)
		{
			const uint16* const From = Raster.Pixels.data() + (Row * StepY >> PartsOfPixel) * Raster.Width + Left;
			for (int32 Column = 0; Column < FSavedLevel::PictureWidth; ++Column)
			{
				constexpr int32 Darkest = 15;
				const int32 Colour = From[Column * StepX >> PartsOfPixel];
				const int32 Shade = ((Colour >> 11) * 20 + (Colour >> 5 & 0x3f) * 16 + (Colour & 0x1f) * 12) / 128;
				Small.push_back(static_cast<uint8>(Darkest - Shade));
			}
		}
		return Small;
	}
}
