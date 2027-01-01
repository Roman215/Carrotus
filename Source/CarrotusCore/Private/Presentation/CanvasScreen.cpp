#include "Presentation/CanvasScreen.h"

#include <algorithm>

namespace Carrotus
{
	void FCanvasScreen::Show(std::span<const uint8> Pixels, int32 Width, int32 Height, int32 ScreenWidth)
	{
		if (Sheets != 0 && Width == ImageWidth && Height == Shown.Height)
		{
			Image.Replace(0, Pixels);
		}
		else
		{
			Image = {};
			Image.Add(Width, Height, Pixels);
			ImageWidth = Width;
			ImagesOver.clear();
			++Sheets;
		}
		Shown.Clear();
		Shown.Colours.resize(1);
		Shown.Width = ScreenWidth;
		Shown.Height = Height;
		Shown.Layers.push_back({(Width - ScreenWidth) / 2, 0, {0, 0, ScreenWidth, Height}, FFrameLayer::Dry});
		Shown.Items.emplace_back().Image = 0;
	}

	void FCanvasScreen::PutOver(const FColouredPicture& Picture, int32 X, int32 Y, int32 Light, FInk Ink)
	{
		constexpr int32 WholeLight = 0x100;
		const auto Over = ImagesOver.begin() + static_cast<std::ptrdiff_t>(Shown.Items.size()) - 1;
		const auto AsLarge = std::find_if(Over, ImagesOver.end(), [&](int32 Each) { return Image.Place(Each).Width == Picture.Width && Image.Place(Each).Height == Picture.Height; });
		if (AsLarge != ImagesOver.end())
		{
			std::iter_swap(Over, AsLarge);
			Image.Replace(*Over, Picture.Pixels);
		}
		else
		{
			ImagesOver.insert(Over, Image.Add(Picture.Width, Picture.Height, Picture.Pixels));
			++Sheets;
		}
		FFrameItem& Item = Shown.Items.emplace_back();
		Item.Image = ImagesOver[Shown.Items.size() - 2];
		Item.X = X;
		Item.Y = Y;
		Item.Ink = Ink;
		Item.Ink.Colours = static_cast<uint8>(Shown.Colours.size());
		FColourSet& Colours = Shown.Colours.emplace_back(Picture.Colours);
		for (FColour& Colour : Colours)
		{
			for (uint8& Shade : Colour)
			{
				Shade = static_cast<uint8>(Shade * Light / WholeLight);
			}
		}
	}
}
