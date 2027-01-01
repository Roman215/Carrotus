#include "MomentPicture.h"

#include "Jazz1/Formats/SavedMoment.h"
#include "Presentation/FewerColours.h"
#include "Presentation/FrameRaster.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		FColour MeanOf(const FColourRaster& Raster, const FBox& Box)
		{
			std::array<int32, 3> Sums{};
			for (int32 Y = Box.Y; Y < Box.Y + Box.Height; ++Y)
			{
				for (int32 X = Box.X; X < Box.X + Box.Width; ++X)
				{
					const FColour& Pixel = Raster.Pixels[static_cast<std::size_t>(Y * Raster.Width + X)];
					for (std::size_t Part = 0; Part < Sums.size(); ++Part)
					{
						Sums[Part] += Pixel[Part];
					}
				}
			}
			FColour Mean{};
			std::ranges::transform(Sums, Mean.begin(), [&Box](int32 Sum) { return static_cast<uint8>(Sum / (Box.Width * Box.Height)); });
			return Mean;
		}
	}

	std::shared_ptr<const FColouredPicture> TakeMomentPicture(const FPlayPicture& Picture, const FPlayWorld& World, const FPlayer& Player)
	{
		constexpr FPixelScale AsMade{};
		constexpr int32 HalfOfPlayer = 16;
		constexpr int32 Width = FSavedMoment::PictureWidth;
		constexpr int32 Height = FSavedMoment::PictureHeight;
		FFrame Frame = Picture.Latest();
		// Panel, words and all that is no part of the level show through no window.
		for (std::size_t Layer = PlayLayer::OnScreen; Layer < Frame.Layers.size(); ++Layer)
		{
			Frame.Layers[Layer].Window = {};
		}
		for (FFrameItem& Item : Frame.Items)
		{
			if (Item.Ink.Colours == ColoursOfGuide)
			{
				Item.Hide();
			}
		}
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Picture.Sheet(), AsMade);
		FColourRaster Raster;
		DrawFrame(Layout, Frame, Picture.Sheet(), AsMade, Raster);

		const FFrameLayer& Level = Frame.Layers[PlayLayer::InLevel];
		const int32 Rows = std::min(World.ViewHeight, Raster.Height - Level.Window.Y);
		const int32 Columns = std::min(Rows * Width / Height, Level.Window.Width);
		const int32 Middle = Level.Window.X + Player.X + HalfOfPlayer - Level.X;
		const int32 Left = std::clamp(Middle - Columns / 2, Level.Window.X, Level.Window.X + Level.Window.Width - Columns);
		std::vector<FColour> Small;
		Small.reserve(static_cast<std::size_t>(Width) * Height);
		for (int32 Y = 0; Y < Height; ++Y)
		{
			for (int32 X = 0; X < Width; ++X)
			{
				const FBox Part{Left + X * Columns / Width, Level.Window.Y + Y * Rows / Height, 0, 0};
				const int32 Right = Left + (X + 1) * Columns / Width;
				const int32 Bottom = Level.Window.Y + (Y + 1) * Rows / Height;
				Small.push_back(MeanOf(Raster, {Part.X, Part.Y, std::max(Right - Part.X, 1), std::max(Bottom - Part.Y, 1)}));
			}
		}
		FFewerColours Fewer = WithFewerColours(Small, FColourSet{}.size());
		auto Taken = std::make_shared<FColouredPicture>(FColouredPicture{Width, Height, std::move(Fewer.Numbers), {}});
		std::ranges::copy(Fewer.Colours, Taken->Colours.begin());
		return Taken;
	}
}
