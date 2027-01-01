#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr int32 Side = 32;
	constexpr int32 PartsOfPixel = 0x10000;
	constexpr FColour Black{0, 0, 0};
	constexpr FColour Red{200, 100, 40};
	constexpr FColour Blue{40, 80, 160};

	enum ENumber : uint8
	{
		RedNumber = 1,
		BlueNumber = 2,
	};

	/** A frame of one layer and one view that both fill the canvas. */
	FFrame OneView()
	{
		FFrame Frame;
		Frame.Width = Side;
		Frame.Height = Side;
		Frame.PartsOfPixel = PartsOfPixel;
		Frame.Layers.push_back({0, 0, {0, 0, Side, Side}, FFrameLayer::Dry});
		Frame.Views.push_back({{0, 0, Side, Side}, {}, {}, {}, {}});
		Frame.Colours[0][RedNumber] = Red;
		Frame.Colours[0][BlueNumber] = Blue;
		return Frame;
	}

	FFrameItem& AddFill(FFrame& Frame, const FBox& Box, uint8 Number)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Kind = EFrameItem::Fill;
		Item.Ink = FInk::Solid(Number);
		Item.OffsetX = Box.X;
		Item.OffsetY = Box.Y;
		Item.Source = {0, 0, Box.Width, Box.Height};
		return Item;
	}

	FFrameItem& AddImage(FFrame& Frame, int32 Image, int32 X, int32 Y)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Image = Image;
		Item.Ink = FInk::Clearing(0);
		Item.OffsetX = X;
		Item.OffsetY = Y;
		return Item;
	}

	/** Everything before the items that are added after this belongs to the views' pictures. */
	void CloseViews(FFrame& Frame)
	{
		Frame.FrontFrom = Frame.Items.size();
	}

	FColourRaster Draw(const FFrame& Frame, const FImageSheet& Sheet)
	{
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1.0, Sheet, {});
		FColourRaster Raster;
		DrawFrame(Layout, Frame, Sheet, {}, Raster);
		return Raster;
	}

	FColour At(const FColourRaster& Raster, int32 X, int32 Y)
	{
		return Raster.Pixels[static_cast<std::size_t>(Y * Raster.Width + X)];
	}
}

TEST_CASE("An ink puts down as many quarters of its colour as it says over what stays of the one below", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	AddFill(Frame, {0, 0, Side, Side}, BlueNumber);
	FFrameItem& Through = AddFill(Frame, {4, 4, 4, 4}, RedNumber);
	Through.Ink.Own = 3;
	Through.Ink.Below = 1;
	FFrameItem& Shining = AddFill(Frame, {10, 4, 4, 4}, RedNumber);
	Shining.Ink.Own = 4;
	Shining.Ink.Below = 4;
	CloseViews(Frame);
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 0, 0) == Blue);
	CHECK(At(Raster, 5, 5) == FColour{160, 95, 70});
	CHECK(At(Raster, 11, 5) == FColour{240, 180, 200});
}

TEST_CASE("An ink can be looked up in a colour set of its own", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	Frame.Colours.emplace_back()[RedNumber] = Blue;
	AddFill(Frame, {0, 0, 4, 4}, RedNumber);
	AddFill(Frame, {4, 0, 4, 4}, RedNumber).Ink.Colours = 1;
	CloseViews(Frame);
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 3, 0) == Red);
	CHECK(At(Raster, 4, 0) == Blue);
}

TEST_CASE("A mirrored image shows its last column first, also when only a part of it is shown", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(4, 1, std::vector<uint8>{RedNumber, 0, 0, BlueNumber});
	FFrame Frame = OneView();
	AddImage(Frame, Image, 0, 0).bMirrored = true;
	FFrameItem& Part = AddImage(Frame, Image, 8, 0);
	Part.bMirrored = true;
	Part.Source = {2, 0, 2, 1};
	CloseViews(Frame);
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 0, 0) == Blue);
	CHECK(At(Raster, 1, 0) == Black);
	CHECK(At(Raster, 3, 0) == Red);
	CHECK(At(Raster, 8, 0) == Blue);
	CHECK(At(Raster, 9, 0) == Black);
}

TEST_CASE("Between two pixels a thing's place and its layer's are cut each by itself, or their distance when it goes from the corner", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	Frame.Layers[0].X = PartsOfPixel / 2;
	for (const bool bFromCorner : {false, true})
	{
		FFrameItem& Item = AddFill(Frame, {0, bFromCorner ? 1 : 0, 1, 1}, RedNumber);
		Item.X = PartsOfPixel * 9 / 4;
		Item.bFromCorner = bFromCorner;
	}
	CloseViews(Frame);
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 2, 0) == Red);
	CHECK(At(Raster, 1, 1) == Red);
}

TEST_CASE("The ground fades to what is far away at the horizon", "[Presentation]")
{
	FImageSheet Sheet;
	FFrame Frame = OneView();
	Frame.Views[0].Ground.Image = Sheet.Add(FFrameGround::Side, FFrameGround::Side, std::vector<uint8>(FFrameGround::Side * FFrameGround::Side, RedNumber));
	Frame.Views[0].Ground.Far = Blue;
	const FColourRaster Raster = Draw(Frame, Sheet);
	const auto Redness = [&Raster](int32 Y) { return int32{At(Raster, 7, Y)[0]}; };
	CHECK(Redness(Side / 2) - Blue[0] < 10);
	for (int32 Row = Side / 2; Row + 1 < Side; ++Row)
	{
		CAPTURE(Row);
		CHECK(Redness(Row) <= Redness(Row + 1));
		CHECK(Redness(Row) == Redness(Side - 1 - Row));
	}
	CHECK(Redness(Side - 1) > Blue[0]);
	CHECK(Redness(Side - 1) <= Red[0]);
}

TEST_CASE("A floor shows its map from above as far as the horizon, and only its first colours in a shadow", "[Presentation]")
{
	constexpr int32 Tile = FFrameFloor::TileSize;
	constexpr int32 MapSize = FFrameFloor::MapSize;
	constexpr uint8 LitBlue = BlueNumber + 4;
	FImageSheet Sheet;
	FFrame Frame = OneView();
	Frame.Colours[0][LitBlue] = {41, 81, 161};
	FFrameFloor& Floor = Frame.Views[0].Floor;
	// Blue ahead of this row of tiles, red on this side of it.
	constexpr int32 FirstRed = 99;
	std::vector<uint8> Map(MapSize * MapSize, 0);
	std::fill_n(Map.begin(), FirstRed * MapSize, uint8{1});
	std::vector<uint8> Tiles(2 * Tile * Tile, RedNumber);
	for (std::size_t Pixel = 0; Pixel < Tiles.size(); ++Pixel)
	{
		Tiles[Pixel] = Pixel % (2 * Tile) < Tile ? RedNumber : LitBlue;
	}
	Floor.Map = Sheet.Add(MapSize, MapSize, Map);
	Floor.Tiles = Sheet.Add(2 * Tile, Tile, Tiles);
	Floor.FirstRow = 8;
	Floor.Horizon = 7;
	Floor.X = 6 * Tile;
	Floor.Y = (FirstRed + 1) * Tile;
	Floor.Column = Side / 2;
	Floor.Row = 24;
	Floor.AheadY = -Tile;
	Floor.AsideX = 1;

	// (24 - Row) / (Row - 7) tiles ahead are more than one above row 15.5.
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 3, 7) == Black);
	CHECK(At(Raster, 3, 8) == FColour{41, 81, 161});
	CHECK(At(Raster, 3, 15) == FColour{41, 81, 161});
	CHECK(At(Raster, 3, 16) == Red);
	CHECK(At(Raster, 3, Side - 1) == Red);

	const std::array<double, 2> Here = Floor.PlaceAt(Floor.Column, Floor.Row);
	CHECK((Here[0] == Floor.X && Here[1] == Floor.Y));
	SECTION("Only the ground around the place is known, and it begins again beyond")
	{
		Floor.Known = 2 * Tile;
		const std::array<double, 2> Far = Floor.PlaceAt(Floor.Column, 15);
		CHECK(Far[1] == Catch::Approx(Floor.Y - 9.0 / 8 * Tile + 2 * Tile));
	}
	SECTION("A shadow")
	{
		Floor.ShadowX = 3;
		Floor.ShadowY = 12;
		Floor.ShadowAcross = 2;
		Floor.ShadowDown = 1;
		const FColourRaster Shaded = Draw(Frame, Sheet);
		CHECK(At(Shaded, 3, 12) == Blue);
		CHECK(At(Shaded, 3, 15) == FColour{41, 81, 161});
		CHECK(At(Shaded, 6, 12) == FColour{41, 81, 161});
	}
}

TEST_CASE("Water shows half of what is behind it from its surface on, and is lighter just below", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	AddFill(Frame, {0, 0, Side, Side}, RedNumber);
	CloseViews(Frame);
	FFrameWater& Water = Frame.Views[0].Water;
	Water.bShown = true;
	Water.Surface = 8 * PartsOfPixel;
	Frame.Colours.emplace_back();
	Water.Colours = 1;
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 3, 7) == Red);
	CHECK(At(Raster, 3, 8)[2] > At(Raster, 3, 20)[2]);
	CHECK(At(Raster, 3, 8 + FFrameWater::LightRows) == FColour{100, 50, 20});
}

TEST_CASE("Light goes evenly from corner to corner of its cells: black at none, whiter than the picture above full", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	AddFill(Frame, {0, 0, Side, Side}, RedNumber);
	CloseViews(Frame);
	AddFill(Frame, {0, 30, 1, 1}, RedNumber);
	FFrameLight& Light = Frame.Views[0].Light;
	Light.Across = Side / FFrameLight::CellSize + 1;
	Light.Corners.assign(static_cast<std::size_t>(Light.Across * Light.Across), FFrameLight::Full);
	for (int32 Row = 0; Row < Light.Across; ++Row)
	{
		Light.Corners[static_cast<std::size_t>(Row * Light.Across)] = 0;
		Light.Corners[static_cast<std::size_t>(Row * Light.Across + 4)] = FFrameLight::Most;
	}
	const FColourRaster Raster = Draw(Frame, Sheet);
	CHECK(At(Raster, 0, 0) == Black);
	CHECK(At(Raster, 4, 0) == FColour{100, 50, 20});
	CHECK(At(Raster, 12, 0) == Red);
	CHECK(At(Raster, 31, 0)[2] > Red[2]);
	// What lies in front of the views is not lit.
	CHECK(At(Raster, 0, 30) == Red);
}

TEST_CASE("A bubble shows what is below from where its image points to, tinted, and black from outside the view", "[Presentation]")
{
	constexpr uint8 Here = FFrameItem::BubbleCentre;
	FImageSheet Sheet;
	const int32 Image = Sheet.Add(8, 1, std::vector<uint8>{0, Here, Here + 4, Here - 20, 0, Here, Here, Here});
	FFrame Frame = OneView();
	AddFill(Frame, {0, 0, 8, Side}, RedNumber);
	AddFill(Frame, {8, 0, Side - 8, Side}, BlueNumber);
	AddImage(Frame, Image, 4, 0).Kind = EFrameItem::Bubble;
	CloseViews(Frame);
	const FColourRaster Raster = Draw(Frame, Sheet);
	const auto Tinted = [](const FColour& Colour) { return FColour{static_cast<uint8>(std::max(Colour[0] - 57, 0)), static_cast<uint8>(Colour[1] + 28), static_cast<uint8>(Colour[2] + 82)}; };
	CHECK(At(Raster, 4, 0) == Red);
	CHECK(At(Raster, 5, 0) == Tinted(Red));
	CHECK(At(Raster, 6, 0) == Tinted(Blue));
	CHECK(At(Raster, 7, 0) == Black);
}

TEST_CASE("What lies in front stays there when something above the canvas is left out", "[Presentation]")
{
	const FImageSheet Sheet;
	FFrame Frame = OneView();
	// Only a mirror could show the first one.
	AddFill(Frame, {0, -10, Side, 5}, RedNumber);
	AddFill(Frame, {0, 0, Side, Side}, RedNumber);
	FFrameItem& Mirror = Frame.Items.emplace_back();
	Mirror.Kind = EFrameItem::Mirror;
	Mirror.OffsetY = Side - 1;
	Mirror.Source = {0, 0, Side, 1};
	CloseViews(Frame);
	AddFill(Frame, {0, 0, Side, 1}, BlueNumber);

	FFrameLayout Layout;
	Layout.LayOut(Frame, nullptr, 1.0, Sheet, {});
	REQUIRE(Layout.FrontFrom() == Layout.AllQuads().size() - 1);
	CHECK(Layout.AllQuads().back().Ink.Set == BlueNumber);
}
