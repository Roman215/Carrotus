#include "StageView.h"

#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Picture/ViewContext.h"
#include "Presentation/FewerColours.h"
#include "Presentation/FrameRaster.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** As large as the menus' other pictures. */
		constexpr int32 ViewWidth = 304;
		constexpr int32 ViewHeight = 190;

		FColour MeanOf(const FColourRaster& Raster, const FBox& Box)
		{
			std::array<int32, 3> Sums{};
			for (int32 Y = Box.Y; Y < Box.Y + Box.Height; ++Y)
			{
				for (int32 X = Box.X; X < Box.X + Box.Width; ++X)
				{
					const FColour& Colour = Raster.Pixels[static_cast<std::size_t>(Y * Raster.Width + X)];
					for (std::size_t Part = 0; Part < Sums.size(); ++Part)
					{
						Sums[Part] += Colour[Part];
					}
				}
			}
			const auto Mean = [Count = Box.Width * Box.Height](int32 Sum) { return static_cast<uint8>((Sum + Count / 2) / Count); };
			return {Mean(Sums[0]), Mean(Sums[1]), Mean(Sums[2])};
		}
	}

	FColouredPicture TakeStageView(const FPlayWorld& World, const FPlayPicture& Picture, int32 AroundX)
	{
		constexpr FPixelScale AsMade{};
		FFrame Frame = Picture.Latest();
		Frame.Items.resize(Frame.FrontFrom);
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1, Picture.Sheet(), AsMade);
		FColourRaster Raster;
		DrawFrame(Layout, Frame, Picture.Sheet(), AsMade, Raster);

		const int32 Height = std::min(World.ViewHeight, World.ViewWidth * ViewHeight / ViewWidth);
		const int32 Width = Height * ViewWidth / ViewHeight;
		const int32 InView = AroundX - Frame.Layers[ViewLayer::Things].X / Frame.PartsOfPixel;
		const int32 Left = std::clamp(InView - Width / 2, 0, World.ViewWidth - Width);
		const int32 Top = (World.ViewHeight - Height) / 2;
		// A small view of several shows its pixels more than once.
		const auto Span = [](int32 Place, int32 Size, int32 Whole)
		{
			const int32 From = Place * Size / Whole;
			return std::pair(From, std::max((Place + 1) * Size / Whole - From, 1));
		};
		std::vector<FColour> Small;
		Small.reserve(static_cast<std::size_t>(ViewWidth * ViewHeight));
		for (int32 Row = 0; Row < ViewHeight; ++Row)
		{
			const auto [Y, Rows] = Span(Row, Height, ViewHeight);
			for (int32 Column = 0; Column < ViewWidth; ++Column)
			{
				const auto [X, Columns] = Span(Column, Width, ViewWidth);
				Small.push_back(MeanOf(Raster, {Left + X, Top + Y, Columns, Rows}));
			}
		}
		// Number 0 is where a picture of the menus has nothing.
		FFewerColours Few = WithFewerColours(Small, std::tuple_size_v<FColourSet> - 1);
		FColouredPicture View{ViewWidth, ViewHeight, std::move(Few.Numbers)};
		std::ranges::transform(View.Pixels, View.Pixels.begin(), [](uint8 Number) { return static_cast<uint8>(Number + 1); });
		std::ranges::copy(Few.Colours, View.Colours.begin() + 1);
		return View;
	}

	std::vector<uint8> WriteStageView(const FColouredPicture& View)
	{
		std::vector<uint8> Bytes;
		for (const int32 Size : {View.Width, View.Height})
		{
			Bytes.push_back(static_cast<uint8>(Size));
			Bytes.push_back(static_cast<uint8>(Size >> 8));
		}
		for (const FColour& Colour : View.Colours)
		{
			Bytes.insert(Bytes.end(), Colour.begin(), Colour.end());
		}
		Bytes.insert(Bytes.end(), View.Pixels.begin(), View.Pixels.end());
		return Bytes;
	}

	std::optional<FColouredPicture> ReadStageView(std::span<const uint8> Bytes)
	{
		FByteReader Reader(Bytes);
		FColouredPicture View;
		View.Width = Reader.U16();
		View.Height = Reader.U16();
		for (FColour& Colour : View.Colours)
		{
			std::ranges::generate(Colour, [&Reader] { return Reader.U8(); });
		}
		const std::span<const uint8> Pixels = Reader.Rest();
		if (!Reader.Ok() || Pixels.empty() || Pixels.size() != static_cast<std::size_t>(View.Width) * static_cast<std::size_t>(View.Height))
		{
			return std::nullopt;
		}
		View.Pixels.assign(Pixels.begin(), Pixels.end());
		return View;
	}
}
