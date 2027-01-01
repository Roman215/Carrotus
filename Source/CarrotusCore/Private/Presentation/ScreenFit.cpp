#include "Presentation/ScreenFit.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		/** A monitor of the time drew a picture of 200 lines with pixels 1.2 times as tall as wide: six rows for five columns. */
		constexpr int32 TallRows = 6;
		constexpr int32 TallColumns = 5;

		int32 ColumnsForRows(int32 Rows)
		{
			return std::max(1, (Rows * TallColumns + TallRows / 2) / TallRows);
		}

		FPixelScale ScaleFor(const FScreenShape& Shape, int32 AreaWidth, int32 AreaHeight, EPixelShape Pixels)
		{
			if (Pixels == EPixelShape::Square || !Shape.bHasTallPixels)
			{
				const int32 Scale = std::max(1, std::min(AreaWidth / Shape.Width, AreaHeight / Shape.Height));
				return {Scale, Scale};
			}
			int32 Rows = std::max(1, AreaHeight / Shape.Height);
			while (Rows > 1 && Shape.Width * ColumnsForRows(Rows) > AreaWidth)
			{
				--Rows;
			}
			return {ColumnsForRows(Rows), Rows};
		}

		/** The whole scale at which the rows an area holds come nearest to the wished number, as a share of it. */
		int32 ScaleForRows(int32 AreaHeight, int32 Wished)
		{
			const int32 Smaller = std::max(1, AreaHeight / Wished);
			// Too many rows at the smaller scale against too few at the next.
			const int64 TooMany = int64{AreaHeight} * AreaHeight;
			const int64 Even = int64{Wished} * Wished * Smaller * (Smaller + 1);
			return TooMany > Even ? Smaller + 1 : Smaller;
		}

		/** As many pixels as cover a length, the last one perhaps only in part. */
		int32 Covering(int32 Length, int32 Scale)
		{
			return (Length + Scale - 1) / Scale;
		}

		/** The picture of a game that shows as many rows as the area has room for; in a narrow area it is less wide than usual, too. */
		FScreenFit FitFreely(const FScreenShape& Shape, int32 AreaWidth, int32 AreaHeight, EPixelShape Pixels)
		{
			const int32 LeastWidth = Shape.Width * 5 / 8;
			const bool bTall = Shape.bHasTallPixels && Pixels == EPixelShape::Tall;
			const auto ScaleOf = [bTall](int32 Rows) { return FPixelScale{bTall ? ColumnsForRows(Rows) : Rows, Rows}; };
			int32 Rows = ScaleForRows(AreaHeight, Shape.FreeHeight);
			while (Rows > 1 && LeastWidth * ScaleOf(Rows).X > AreaWidth)
			{
				--Rows;
			}
			const FPixelScale Scale = ScaleOf(Rows);
			const int32 Width = std::clamp((Covering(AreaWidth, Scale.X) + 1) / 2 * 2, LeastWidth, Shape.Width);
			return {Scale, Width, std::min(Covering(AreaHeight, Scale.Y), Shape.FreeHeight * 3 / 2)};
		}

		/** As much more of the level on both sides as the view may have. */
		void Widen(FScreenFit& Fit, int32 MostWidth, int32 AreaWidth, EViewWidth View)
		{
			int32 Across = Covering(AreaWidth, Fit.Scale.X);
			if (View == EViewWidth::Wide)
			{
				// A 16:9 picture as tall as the game's own.
				Across = std::min(Across, Fit.Height * Fit.Scale.Y * 16 / (9 * Fit.Scale.X));
			}
			// As much on the one side as on the other, and nothing at all where not even the game's own picture fits.
			const int32 More = std::max(Across - Fit.Width + 1, 0) / 2 * 2;
			Fit.Width = AreaWidth < Fit.Width * Fit.Scale.X ? Fit.Width : std::min(Fit.Width + More, MostWidth);
		}
	}

	FScreenFit FitScreen(const FScreenShape& Shape, int32 AreaWidth, int32 AreaHeight, EViewWidth View, EPixelShape Pixels)
	{
		const bool bFree = Shape.FreeHeight != 0 && View != EViewWidth::Original;
		FScreenFit Fit = bFree ? FitFreely(Shape, AreaWidth, AreaHeight, Pixels) : FScreenFit{ScaleFor(Shape, AreaWidth, AreaHeight, Pixels), Shape.Width, Shape.Height};
		if (View != EViewWidth::Original)
		{
			Widen(Fit, Shape.MostWidth, AreaWidth, View);
		}
		return Fit;
	}

	FPlayFit FitPlay(const FScreenShape& Own, const FScreenShape& Level, const FScreenShape& Hud, FDisplaySize Area, EViewWidth View, EPixelShape Pixels)
	{
		const bool bOriginal = View == EViewWidth::Original;
		if (bOriginal)
		{
			const FScreenFit Whole = FitScreen(Own, Area.Width, Area.Height, View, Pixels);
			Area = {std::min(Whole.Width * Whole.Scale.X, Area.Width), std::min(Whole.Height * Whole.Scale.Y, Area.Height)};
			View = EViewWidth::Window;
		}
		FPlayFit Fit{FitScreen(Level, Area.Width, Area.Height, View, Pixels), FitScreen(Hud, Area.Width, Area.Height, View, Pixels).Scale, {}};
		FScreenFit& Canvas = Fit.Level;
		if (bOriginal && Level.FreeHeight != 0)
		{
			// Pixels cut in two would stand beside its place.
			Canvas.Width = std::min(Canvas.Width, Area.Width / Canvas.Scale.X / 2 * 2);
			Canvas.Height = std::min(Canvas.Height, Area.Height / Canvas.Scale.Y);
		}
		const FBox Whole{0, 0, Canvas.Width * Canvas.Scale.X, Canvas.Height * Canvas.Scale.Y};
		Fit.Seen = Common(Whole, {(Whole.Width - Area.Width) / 2, (Whole.Height - Area.Height) / 2, Area.Width, Area.Height});
		return Fit;
	}

	FPartyFit FitParty(const FScreenShape& Own, const FScreenShape& Level, const FScreenShape& Hud, FDisplaySize Area, const FViewGrid& Grid, EViewWidth View, EPixelShape Pixels)
	{
		const FDisplaySize Cell{Area.Width / Grid.Across, Area.Height / Grid.Down};
		FPartyFit Fit{FitPlay(Own, Level, Hud, Cell, View, Pixels), {}, Grid};
		FScreenFit& One = Fit.View.Level;
		const FPixelScale Scale = One.Scale;
		const int32 Across = std::max(Cell.Width / Scale.X / 2 * 2, 2);
		const int32 Down = std::max(Cell.Height / Scale.Y, 1);
		One.Width = std::min(One.Width, Across);
		One.Height = std::min(One.Height, Down);
		Fit.View.Seen = {0, 0, One.Width * Scale.X, One.Height * Scale.Y};
		Fit.Canvas = {Scale, Across * Grid.Across, Down * Grid.Down};
		return Fit;
	}
}
