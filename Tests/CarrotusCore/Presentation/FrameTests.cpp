#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"

#include <catch_amalgamated.hpp>

#include <string>

using namespace Carrotus;

namespace
{
	constexpr int32 Width = 12;
	constexpr int32 Height = 8;

	/** A frame of one layer that fills the canvas, over a background of zeros. */
	FFrame OneLayer(int32 X = 0, int32 Y = 0)
	{
		FFrame Frame;
		Frame.Width = Width;
		Frame.Height = Height;
		Frame.Layers.push_back({X, Y, {0, 0, Width, Height}, FFrameLayer::Dry});
		return Frame;
	}

	FFrameItem& AddFill(FFrame& Frame, const FBox& Box, uint8 Number)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Kind = EFrameItem::Fill;
		Item.Ink = FInk::Solid(Number);
		Item.X = Box.X;
		Item.Y = Box.Y;
		Item.Source = {0, 0, Box.Width, Box.Height};
		return Item;
	}

	FFrameItem& AddImage(FFrame& Frame, int32 Image, int32 X, int32 Y)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Image = Image;
		Item.Ink = FInk::Clearing(0);
		Item.X = X;
		Item.Y = Y;
		return Item;
	}

	FRaster Draw(const FFrame& Frame, const FImageSheet& Sheet, const FFrame* Previous = nullptr, double Alpha = 1.0, FPixelScale Scale = {})
	{
		FFrameLayout Layout;
		Layout.LayOut(Frame, Previous, Alpha, Sheet, Scale);
		const int32 Across = Frame.Width * Scale.X;
		const int32 Down = Frame.Height * Scale.Y;
		FRaster Raster{Across, Down, std::vector<uint8>(static_cast<std::size_t>(Across * Down))};
		DrawQuads(Layout.AllQuads(), Sheet, Raster);
		return Raster;
	}

	/** A row of the picture, a letter for each number: '.' is 0, 'a' is 1, and capitals are the same in the upper half. */
	std::string Row(const FRaster& Raster, int32 Y)
	{
		std::string Text;
		for (int32 X = 0; X < Raster.Width; ++X)
		{
			const uint8 Number = Raster.Numbers[static_cast<std::size_t>(Y * Raster.Width + X)];
			const char First = Number >= 0x80 ? 'A' : 'a';
			Text += Number == 0 ? '.' : static_cast<char>(First + (Number & 0x7f) - 1);
		}
		return Text;
	}
}

TEST_CASE("Images show in their window, and what is clear lets through what is below", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(4, 2, std::vector<uint8>{1, 0, 2, 3, 4, 5, 0, 6});
	FFrame Frame = OneLayer(100, 50);
	Frame.Layers[0].Window = {1, 1, 9, 6};
	AddFill(Frame, {99, 49, 40, 2}, 26);
	AddImage(Frame, Image, 101, 50);
	AddImage(Frame, Image, 107, 50);
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 0) == "............");
	CHECK(Row(Raster, 1) == ".zazbczzaz..");
	CHECK(Row(Raster, 2) == "..de.f..de..");
}

TEST_CASE("A frame ends at its edges, however far a window in it goes on", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneLayer();
	Frame.Layers[0].Window = {0, 0, Width + 5, Height + 40};
	Frame.Layers.push_back(Frame.Layers[0]);
	Frame.Layers.back().Scale = {2, 2};
	Frame.Views.emplace_back().Window = Frame.Layers[0].Window;
	AddFill(Frame, {-3, 5, 60, 90}, 1);
	AddFill(Frame, {-3, 2, 60, 90}, 2).Layer = 1;
	for (const FPixelScale Scale : {FPixelScale{}, FPixelScale{3, 2}})
	{
		CAPTURE(Scale.X, Scale.Y);
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1.0, Sheet, Scale);
		const FBox Whole{0, 0, Width * Scale.X, Height * Scale.Y};
		REQUIRE(Layout.AllQuads().size() == 2);
		for (const FFrameQuad& Quad : Layout.AllQuads())
		{
			CHECK(Common(Quad.Box, Whole) == Quad.Box);
		}
		CHECK(Layout.AllViews().front().Window == Whole);
	}
}

TEST_CASE("A part of an image can be shown, cut by a box that another item takes along", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(6, 1, std::vector<uint8>{1, 2, 3, 4, 5, 6});
	FFrame Frame = OneLayer();
	AddImage(Frame, Image, 0, 0).Source = {2, 0, 3, 1};
	FFrameItem& Cut = AddImage(Frame, Image, 1, 2);
	Cut.CutBy = 0;
	Cut.Cut = {2, 0, 2, 5};
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 0) == "cde.........");
	CHECK(Row(Raster, 2) == "..bc........");
}

TEST_CASE("An item that is hidden shows nothing, and those after it are cut as before", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(6, 1, std::vector<uint8>{1, 2, 3, 4, 5, 6});
	FFrame Frame = OneLayer();
	const EFrameItem Kind = GENERATE(EFrameItem::Image, EFrameItem::Fill, EFrameItem::Strip, EFrameItem::Glass);
	CAPTURE(static_cast<int32>(Kind));
	AddImage(Frame, Image, 0, 4);
	AddImage(Frame, Image, 0, 4).Kind = Kind;
	Frame.Items.back().Source = {0, 0, 6, 1};
	AddImage(Frame, Image, 0, 0);
	FFrameItem& Cut = AddImage(Frame, Image, 1, 2);
	Cut.CutBy = 2;
	Cut.Cut = {2, 0, 2, 5};
	Frame.Items[1].Hide();
	Frame.Items[2].Hide();
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 0) == "............");
	CHECK(Row(Raster, 2) == "..bc........");
	CHECK(Row(Raster, 4) == "abcdef......");
}

TEST_CASE("Below the water everything takes the upper half's colours", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneLayer(0, 10);
	Frame.Layers[0].WetFrom = 12;
	AddFill(Frame, {2, 11, 3, 3}, 1);
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 1) == "..aaa.......");
	CHECK(Row(Raster, 2) == "..AAA.......");
	CHECK(Row(Raster, 3) == "..AAA.......");
}

TEST_CASE("What needs all numbers of a set has another below the water, which glass leads into and out of", "[Presentation]")
{
	constexpr uint8 WetHalf = 0x80;
	const FImageSheet Sheet;
	FFrame Frame = OneLayer(0, 10);
	Frame.Layers[0].WetFrom = 12;
	Frame.WholeSets = {{1, 3, 4}};
	const auto AddGlass = [&](const FBox& Box, const FInk& Ink)
	{
		FFrameItem& Glass = AddFill(Frame, Box, 0);
		Glass.Kind = EFrameItem::Glass;
		Glass.Ink = Ink;
	};
	const auto Last = [&](const FBox& Box)
	{
		AddFill(Frame, {0, 11, 2, 3}, 0x95).Ink.Colours = 1;
		AddFill(Frame, {4, 11, 2, 3}, 0x15).Ink.Colours = 2;
		AddGlass(Box, {1, 0, 0xff, WetHalf});
		AddGlass(Box, {1, 0, 0x8f, 0});
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1.0, Sheet, {});
		return Layout.AllQuads();
	};
	const auto Is = [](const FFrameQuad& Quad, uint8 Colours, uint8 Number) { return Quad.Ink.Colours == Colours && Quad.Ink.Of(0) == Number; };
	const std::vector<FFrameQuad> OfOwn = Last({0, 11, 1, 2});
	// Dry and wet, of the one and of the other; then the glass over a dry pixel and a wet one, and the shades that are left of all of them.
	REQUIRE(OfOwn.size() == 10);
	CHECK(Is(OfOwn[0], 1, 0x95));
	CHECK(Is(OfOwn[1], 3, 0x95));
	CHECK(Is(OfOwn[2], 2, 0x15));
	CHECK(Is(OfOwn[3], 2, 0x95));
	CHECK(Is(OfOwn[4], 3, 0x95));
	CHECK(Is(OfOwn[5], 3, 0x95));
	CHECK(Is(OfOwn[6], 4, 0x05));
	CHECK(Is(OfOwn[7], 4, 0x85));
	CHECK(Is(OfOwn[8], 4, 0x85));
	CHECK(Is(OfOwn[9], 4, 0x85));
}

TEST_CASE("Glass shows what is below in another ink, only where its mask is in the upper half", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Mask = Sheet.Add(4, 1, std::vector<uint8>{0x80, 0x7f, 0xff, 0});
	FFrame Frame = OneLayer();
	AddFill(Frame, {0, 0, 6, 2}, 5);
	FFrameItem& Glass = AddFill(Frame, {1, 0, 4, 1}, 0);
	Glass.Kind = EFrameItem::Glass;
	Glass.Ink = {1, 0, 0x01, 0x82};
	Glass.Mask = Mask;
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 0) == "eCeCee......");
	CHECK(Row(Raster, 1) == "eeeeee......");
}

TEST_CASE("A mirror's rows show what is four times as far up, its first one in steps of four pixels", "[Presentation]")
{
	FImageSheet Sheet;
	std::vector<uint8> Pixels;
	for (uint8 Line = 0; Line < 7; ++Line)
	{
		Pixels.insert(Pixels.end(), {static_cast<uint8>(Line * 3 + 1), static_cast<uint8>(Line * 3 + 2), 25, 26});
	}
	const int32 Image = Sheet.Add(4, 7, Pixels);
	FFrame Frame = OneLayer(0, 3);
	AddImage(Frame, Image, 0, 0);
	FFrameItem& Mirror = AddFill(Frame, {0, 6, 4, 3}, 0);
	Mirror.Kind = EFrameItem::Mirror;
	Mirror.Ink = {};
	const FRaster Raster = Draw(Frame, Sheet);
	CHECK(Row(Raster, 2) == "pqyz........");
	CHECK(Row(Raster, 3) == "ssss........");
	CHECK(Row(Raster, 4) == "jkyz........");
	// What this one shows is above the window.
	CHECK(Row(Raster, 5) == "abyz........");
}

TEST_CASE("Between two steps things are on their way, to the display's own pixel", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Before = OneLayer(0, 0);
	AddFill(Before, {1, 0, 1, 1}, 1).Key = 7;
	AddFill(Before, {9, 0, 1, 1}, 2);
	FFrame After = OneLayer(2, 0);
	AddFill(After, {4, 0, 1, 1}, 1).Key = 7;
	AddFill(After, {9, 0, 1, 1}, 2);
	const FPixelScale Scale{4, 1};
	CHECK(Row(Draw(After, Sheet, &Before, 0.0, Scale), 0).substr(0, 40) == "....aaaa............................bbbb");
	CHECK(Row(Draw(After, Sheet, &Before, 0.5, Scale), 0).substr(0, 40) == "......aaaa......................bbbb....");
	CHECK(Row(Draw(After, Sheet, &Before, 1.0, Scale), 0).substr(0, 40) == "........aaaa................bbbb........");
}

TEST_CASE("Light knows what is as near as itself, and the window it stays in", "[Presentation]")
{
	FFrame Frame;
	Frame.Width = 40;
	Frame.Height = 20;
	// A sky and a level behind each other in two windows, and signs over both.
	for (const int32 Left : {0, 20})
	{
		Frame.Layers.push_back({.Window = {Left, 0, 20, 20}});
		Frame.Layers.push_back({.Window = {Left, 0, 20, 20}, .bIsLit = true});
		Frame.Layers.push_back({.Window = {Left, 0, 20, 20}, .bIsLit = true});
	}
	Frame.Layers.push_back({.Window = {0, 0, 40, 20}});
	for (std::size_t Layer = 0; Layer < Frame.Layers.size(); ++Layer)
	{
		FFrameItem& Fill = Frame.Items.emplace_back();
		Fill.Kind = EFrameItem::Fill;
		Fill.Layer = static_cast<uint8>(Layer);
		Fill.Source = {0, 0, 4, 4};
	}
	FFrameLayout Layout;
	Layout.LayOut(Frame, nullptr, 1.0, FImageSheet{}, {2, 3});
	REQUIRE(Layout.AllQuads().size() == Frame.Layers.size());
	for (std::size_t Quad = 0; Quad < Frame.Layers.size(); ++Quad)
	{
		CHECK(Layout.AllQuads()[Quad].bIsLit == Frame.Layers[Quad].bIsLit);
	}
	CHECK(Layout.AllLitWindows() == std::vector<FBox>{{0, 0, 40, 60}, {40, 0, 40, 60}});
}

TEST_CASE("A layer can have pixels of its own size, and the water of the level it lies over", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(2, 1, std::vector<uint8>{1, 2});
	FFrame Frame = OneLayer(0, 10);
	Frame.Layers[0].WetFrom = 12;
	FFrameLayer& Over = Frame.Layers.emplace_back();
	Over.X = -1;
	Over.Window = {1, 2, 9, 6};
	Over.Scale = {3, 2};
	Over.WaterOf = 0;
	AddFill(Frame, {0, 10, 12, 8}, 26);
	AddImage(Frame, Image, 0, 0).Layer = 1;
	AddImage(Frame, Image, 0, 1).Layer = 1;
	const FRaster Raster = Draw(Frame, Sheet, nullptr, 1.0, {2, 2});
	CHECK(Row(Raster, 1) == "zzzzzzzzzzzzzzzzzzzzzzzz");
	CHECK(Row(Raster, 2) == "zzzzaaabbbzzzzzzzzzzzzzz");
	CHECK(Row(Raster, 3) == Row(Raster, 2));
	CHECK(Row(Raster, 4) == "ZZZZAAABBBZZZZZZZZZZZZZZ");
	CHECK(Row(Raster, 6) == "ZZZZZZZZZZZZZZZZZZZZZZZZ");
}

TEST_CASE("What is put elsewhere is not shown on a way there", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Before = OneLayer(0, 0);
	AddFill(Before, {500, 0, 1, 1}, 1).Key = 7;
	FFrame After = OneLayer(300, 0);
	AddFill(After, {302, 0, 1, 1}, 1).Key = 7;
	CHECK(Row(Draw(After, Sheet, &Before, 0.25), 0) == "..a.........");
}
