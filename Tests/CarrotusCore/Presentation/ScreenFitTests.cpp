#include "Presentation/ScreenFit.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr FScreenShape Shape{320, 200, 1200};

	FScreenFit Fit(int32 Width, int32 Height, EViewWidth View = EViewWidth::Window, EPixelShape Pixels = EPixelShape::Square)
	{
		return FitScreen(Shape, Width, Height, View, Pixels);
	}
}

TEST_CASE("A window's shape gives the pixels shown side by side at the largest whole scale", "[Presentation]")
{
	CHECK(Fit(240, 150) == FScreenFit{{1, 1}, 320, 200});
	CHECK(Fit(640, 400) == FScreenFit{{2, 2}, 320, 200});
	// The outermost pixels are seen in part rather than leaving a gap.
	CHECK(Fit(642, 400) == FScreenFit{{2, 2}, 322, 200});
	CHECK(Fit(1920, 1080) == FScreenFit{{5, 5}, 384, 200});
	CHECK(Fit(2560, 1440) == FScreenFit{{7, 7}, 366, 200});
	CHECK(Fit(5120, 1440) == FScreenFit{{7, 7}, 732, 200});
	CHECK(Fit(9000, 1440) == FScreenFit{{7, 7}, Shape.MostWidth, 200});
}

TEST_CASE("The picture covers its window from side to side", "[Presentation]")
{
	for (const EPixelShape Pixels : {EPixelShape::Square, EPixelShape::Tall})
	{
		for (int32 Width = 640; Width <= 5120; Width += 7)
		{
			const FScreenFit Found = Fit(Width, 1440 * Width / 5120 + 200, EViewWidth::Window, Pixels);
			CAPTURE(Width, Found.Width, Found.Scale.X);
			CHECK(Found.Width * Found.Scale.X >= Width);
			CHECK((Found.Width - 2) * Found.Scale.X < Width);
			CHECK(Found.Width % 2 == 0);
		}
	}
}

TEST_CASE("A 16:9 view shows as much in any window, the original's none more", "[Presentation]")
{
	CHECK(Fit(5120, 1440, EViewWidth::Wide) == FScreenFit{{7, 7}, 356, 200});
	// A narrower window than 16:9 shows what it holds.
	CHECK(Fit(1600, 1200, EViewWidth::Wide) == FScreenFit{{5, 5}, 320, 200});
	CHECK(Fit(5120, 1440, EViewWidth::Original) == FScreenFit{{7, 7}, 320, 200});
}

TEST_CASE("Tall pixels take the whole pair of scales nearest their shape that fits", "[Presentation]")
{
	constexpr EPixelShape Tall = EPixelShape::Tall;
	CHECK(Fit(5120, 1440, EViewWidth::Window, Tall) == FScreenFit{{6, 7}, 854, 200});
	CHECK(Fit(1920, 1080, EViewWidth::Original, Tall) == FScreenFit{{4, 5}, 320, 200});
	CHECK(Fit(1280, 800, EViewWidth::Original, Tall) == FScreenFit{{3, 4}, 320, 200});
	CHECK(Fit(640, 400, EViewWidth::Original, Tall) == FScreenFit{{2, 2}, 320, 200});
	// A window too narrow for the pair its height allows takes a smaller one.
	CHECK(Fit(1000, 1400, EViewWidth::Original, Tall) == FScreenFit{{3, 4}, 320, 200});
	CHECK(Fit(300, 1400, EViewWidth::Original, Tall) == FScreenFit{{1, 1}, 320, 200});
}

TEST_CASE("A game without a height of its own fills the window at the scale nearest to the wished rows", "[Presentation]")
{
	constexpr FScreenShape Free{640, 480, 2560, 500, false};
	const auto FitFree = [&](int32 Width, int32 Height, EViewWidth View = EViewWidth::Window) { return FitScreen(Free, Width, Height, View, EPixelShape::Tall); };
	CHECK(FitFree(5120, 1440) == FScreenFit{{3, 3}, 1708, 480});
	CHECK(FitFree(2480, 1395) == FScreenFit{{3, 3}, 828, 465});
	CHECK(FitFree(3440, 1440) == FScreenFit{{3, 3}, 1148, 480});
	CHECK(FitFree(1920, 1080) == FScreenFit{{2, 2}, 960, 540});
	CHECK(FitFree(3840, 2160) == FScreenFit{{4, 4}, 960, 540});
	CHECK(FitFree(1280, 720) == FScreenFit{{2, 2}, 640, 360});
	CHECK(FitFree(1024, 768) == FScreenFit{{2, 2}, 512, 384});
	CHECK(FitFree(640, 480) == FScreenFit{{1, 1}, 640, 480});
	// So narrow a window has bars above and below.
	CHECK(FitFree(1080, 1920) == FScreenFit{{2, 2}, 540, 750});
	CHECK(FitFree(5120, 1440, EViewWidth::Wide) == FScreenFit{{3, 3}, 854, 480});
	CHECK(FitFree(5120, 1440, EViewWidth::Original) == FScreenFit{{3, 3}, 640, 480});
	CHECK(FitFree(1920, 1080, EViewWidth::Original) == FScreenFit{{2, 2}, 640, 480});
}

TEST_CASE("A level seen from further away fills the window, with a HUD as large as before", "[Presentation]")
{
	constexpr FScreenShape Far{640, 480, 2560, 500};
	const auto Fitted = [&](const FScreenShape& Level, FDisplaySize Area, EViewWidth View = EViewWidth::Window, EPixelShape Pixels = EPixelShape::Square)
	{ return FitPlay(Shape, Level, Shape, Area, View, Pixels); };

	const FPlayFit Usual = Fitted(Shape, {5120, 1440});
	CHECK(Usual.Level == Fit(5120, 1440));
	CHECK_FALSE(Usual.HasOwnHud());

	const FPlayFit FromAfar = Fitted(Far, {5120, 1440});
	CHECK(FromAfar.Level == FScreenFit{{3, 3}, 1708, 480});
	CHECK(FromAfar.Hud == FPixelScale{7, 7});
	CHECK(FromAfar.Seen == FBox{2, 0, 5120, 1440});
	CHECK(FromAfar.HasOwnHud());
	CHECK(Fitted(Far, {5120, 1440}, EViewWidth::Window, EPixelShape::Tall).Hud == FPixelScale{6, 7});

	// The original's place on the screen, and no pixel of it beside that.
	const FPlayFit Original = Fitted(Far, {5120, 1440}, EViewWidth::Original);
	CHECK(Original.Hud == FPixelScale{7, 7});
	CHECK(Original.Level.Width * Original.Level.Scale.X <= 2240);
	CHECK(Original.Level.Height * Original.Level.Scale.Y <= 1400);
	CHECK(Original.Seen == FBox{0, 0, Original.Level.Width * Original.Level.Scale.X, Original.Level.Height * Original.Level.Scale.Y});
	for (const EPixelShape Pixels : {EPixelShape::Square, EPixelShape::Tall})
	{
		for (int32 Height = 200; Height <= 2160; Height += 7)
		{
			for (const int32 Width : {Height * 4 / 3, Height * 16 / 9, Height * 32 / 9})
			{
				const FPlayFit Found = Fitted(Far, {Width, Height}, EViewWidth::Window, Pixels);
				CAPTURE(Width, Height, Found.Level.Width, Found.Level.Height, Found.Level.Scale.X);
				CHECK(Found.Seen.Width == Width);
				CHECK(Found.Seen.Height == Height);
				CHECK(Found.Hud == FitScreen(Shape, Width, Height, EViewWidth::Window, Pixels).Scale);
			}
		}
	}
}

TEST_CASE("Several views of a screen are all alike, in whole pixels, and fill it", "[Presentation][Party]")
{
	constexpr FScreenShape Shared{320, 200, 1200, 240};
	for (const FDisplaySize Area : {FDisplaySize{1280, 720}, {1920, 1080}, {2480, 1395}, {3440, 1440}, {5120, 1440}, {640, 480}})
	{
		for (int32 Players = 2; Players <= 4; ++Players)
		{
			for (const EPixelShape Pixels : {EPixelShape::Square, EPixelShape::Tall})
			{
				const FViewGrid Grid = FViewGrid::For(Players, Area.Width, Area.Height);
				const FPartyFit Found = FitParty(Shape, Shared, Shared, Area, Grid, EViewWidth::Window, Pixels);
				const FPixelScale Scale = Found.Canvas.Scale;
				CAPTURE(Area.Width, Area.Height, Players, Found.View.Level.Width, Found.View.Level.Height, Scale.X, Scale.Y);
				CHECK(Grid.Across * Grid.Down >= Players);
				CHECK(Found.View.Level.Scale == Scale);
				CHECK(Found.Canvas.Width * Scale.X <= Area.Width);
				CHECK(Found.Canvas.Height * Scale.Y <= Area.Height);
				CHECK(Found.Canvas.Width * Scale.X > Area.Width - 2 * Grid.Across * Scale.X - Grid.Across);
				CHECK(Found.Canvas.Height * Scale.Y > Area.Height - Grid.Down * Scale.Y - Grid.Down);
				for (int32 Player = 0; Player < Players; ++Player)
				{
					const FBox Window = Found.WindowOf(Player);
					CHECK((Window.X >= 0 && Window.Y >= 0));
					CHECK((Window.X + Window.Width <= Found.Canvas.Width && Window.Y + Window.Height <= Found.Canvas.Height));
				}
			}
		}
	}
}

TEST_CASE("A picture of any height covers its window", "[Presentation]")
{
	constexpr FScreenShape Free{640, 480, 2560, 500, false};
	for (int32 Height = 400; Height <= 2160; Height += 5)
	{
		for (const int32 Width : {Height * 4 / 3, Height * 16 / 9, Height * 32 / 9})
		{
			const FScreenFit Found = FitScreen(Free, Width, Height, EViewWidth::Window, EPixelShape::Square);
			CAPTURE(Width, Height, Found.Width, Found.Height, Found.Scale.X);
			CHECK(Found.Width * Found.Scale.X >= Width);
			CHECK(Found.Height * Found.Scale.Y >= Height);
			CHECK((Found.Height - 1) * Found.Scale.Y < Height);
		}
	}
}
