#include "Presentation/FrameForCard.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr int32 Width = 320, Height = 200;

	/** A frame of one layer that fills it, in one view. */
	FFrame OneView()
	{
		FFrame Frame;
		Frame.Width = Width;
		Frame.Height = Height;
		Frame.Layers.push_back({0, 0, {0, 0, Width, Height}, FFrameLayer::Dry});
		Frame.Views.emplace_back().Window = {0, 0, Width, Height};
		return Frame;
	}

	FFrameItem& AddFill(FFrame& Frame, const FBox& Box, EFrameItem Kind = EFrameItem::Fill)
	{
		FFrameItem& Item = Frame.Items.emplace_back();
		Item.Kind = Kind;
		Item.Ink = FInk::Solid(1);
		Item.X = Box.X;
		Item.Y = Box.Y;
		Item.Source = {0, 0, Box.Width, Box.Height};
		return Item;
	}

	FFrameForCard Ready(const FFrame& Frame, FPixelScale Scale, const FPictureLook& Look = {})
	{
		const FImageSheet Sheet;
		FFrameLayout Layout;
		Layout.LayOut(Frame, nullptr, 1.0, Sheet, Scale);
		return FFrameForCard(Layout, Frame, Sheet, Scale, Look);
	}
}

TEST_CASE("What a card draws in one go lies in one run, and what is over the views in another", "[Presentation]")
{
	FFrame Frame = OneView();
	AddFill(Frame, {0, 0, 10, 10});
	AddFill(Frame, {20, 0, 10, 10});
	AddFill(Frame, {40, 0, 10, 10});
	Frame.FrontFrom = 2;
	const FFrameForCard Card = Ready(Frame, {3, 3});
	CHECK(Card.Size == FInts2{Width * 3, Height * 3});
	CHECK(Card.Quads.size() == 9);
	CHECK(Card.Quads[3] == FInts4{60, 0, 30, 30});
	REQUIRE(Card.Runs.size() == 1);
	CHECK(Card.Runs[0].First == 0);
	CHECK(Card.Runs[0].Count == 2);
	REQUIRE(Card.FrontRuns.size() == 1);
	CHECK(Card.FrontRuns[0].First == 2);
	CHECK(Card.FrontRuns[0].Count == 1);
	CHECK(Card.LitWindows.size() == 1);
	CHECK_FALSE(Card.NeedsPicture());
	CHECK_FALSE(Card.HasRoomBesideViews());
	CHECK_FALSE(Card.bIsFineBehind);
}

TEST_CASE("A picture that goes through water is drawn before it is seen", "[Presentation]")
{
	FFrame Frame = OneView();
	Frame.Views[0].Water.bShown = true;
	Frame.Views[0].Water.Surface = 150;
	const FFrameForCard Card = Ready(Frame, {2, 2});
	REQUIRE(Card.Views.size() == 1);
	CHECK(Card.Views[0].IsChanged());
	CHECK(Card.Views[0].WaterSurface == 150 * 2);
	CHECK(Card.Views[0].WaterRows.size() == static_cast<std::size_t>(Height));
	CHECK(Card.NeedsPicture());
	Frame.Views[0].Water.Surface = Height * 2;
	const FFrameForCard Dry = Ready(Frame, {2, 2});
	CHECK_FALSE(Dry.NeedsPicture());
	CHECK(Dry.Views[0].WaterSurface == Height * 2);
}

TEST_CASE("Views that leave room beside them are known by it", "[Presentation]")
{
	FFrame Frame = OneView();
	Frame.Views[0].Window.Width = Width / 2 - 1;
	CHECK(Ready(Frame, {2, 2}).HasRoomBesideViews());
	Frame.Views.emplace_back(Frame.Views[0]).Window.X = Width / 2 + 1;
	CHECK(Ready(Frame, {2, 2}).HasRoomBesideViews());
	Frame.Views[0].Window.Width = Width / 2;
	Frame.Views[1].Window = {Width / 2, 0, Width / 2, Height};
	CHECK_FALSE(Ready(Frame, {2, 2}).HasRoomBesideViews());
}

TEST_CASE("A look needs steps to smooth and rows to draw apart", "[Presentation]")
{
	const FPictureLook Smooth{.bSmooths = true}, Tube{.bIsOnTube = true};
	FFrame Frame = OneView();
	CHECK(Ready(Frame, {2, 3}, Smooth).HasStepsToSmooth());
	CHECK(Ready(Frame, {2, 3}, Smooth).bIsFineBehind);
	CHECK_FALSE(Ready(Frame, {1, 1}, Smooth).HasStepsToSmooth());
	CHECK_FALSE(Ready(Frame, {2, 3}).HasStepsToSmooth());
	CHECK(Ready(Frame, {2, 3}).TubeLines() == 0);
	CHECK(Ready(Frame, {2, 3}, Tube).TubeLines() == 2);
	Frame.Height = 480;
	CHECK(Ready(Frame, {2, 2}, Tube).TubeLines() == 1);
}

TEST_CASE("Windows side by side still are in a smaller picture", "[Presentation]")
{
	const FShrunkWindow Left = ShrinkWindow({0, 0, 501, 400}, {1003, 400}, {251, 100});
	const FShrunkWindow Right = ShrinkWindow({501, 0, 502, 400}, {1003, 400}, {251, 100});
	CHECK(Left.Part.X == 0);
	CHECK(Left.Part.X + Left.Part.Width == Right.Part.X);
	CHECK(Right.Part.X + Right.Part.Width == 251);
	CHECK(Left.Part.Height == 100);
	CHECK(Left.Bounds[2] + 1.0f == Right.Bounds[0]);
}
