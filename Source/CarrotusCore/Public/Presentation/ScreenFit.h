#pragma once

#include "Presentation/FrameLayout.h"
#include "Presentation/ViewGrid.h"
#include "Settings/PlayerSettings.h"

namespace Carrotus
{
	/** The size of a game's own picture, and how large it can be shown. */
	struct FScreenShape
	{
		int32 Width = 320;
		int32 Height = 200;
		int32 MostWidth = 320;
		/** For a game that could be played at different heights: about so many rows fill the area. 0 for one that always has Height. */
		int32 FreeHeight = 0;
		/** Its monitors drew pixels taller than wide. */
		bool bHasTallPixels = true;
	};

	inline constexpr FScreenShape FirstGameShape{320, 200, 1200};
	inline constexpr FScreenShape SecondGameShape{640, 480, 2560, 500, false};

	/** How a game's picture is drawn in an area: the scale of its pixels, and how many of them it shows. */
	struct FScreenFit
	{
		FPixelScale Scale;
		int32 Width = 0;
		int32 Height = 0;

		friend bool operator==(const FScreenFit&, const FScreenFit&) = default;
	};

	/** How a level lies in an area with a HUD over it, whose pixels may be of another size. */
	struct FPlayFit
	{
		/** The level's picture, on which everything else stands. */
		FScreenFit Level{{}, 320, 200};
		FPixelScale Hud;
		/** What of the picture is in the area, in pixels of the display. */
		FBox Seen{0, 0, 320, 200};

		bool HasOwnHud() const { return Hud != Level.Scale; }
		/** Where something so large in pixels of the HUD lies at the lower edge, in the middle; in pixels of the display. */
		FBox AtLowerEdge(int32 Width, int32 Height) const
		{
			return {Seen.X + (Seen.Width - Width * Hud.X) / 2, Seen.Y + Seen.Height - Height * Hud.Y, Width * Hud.X, Height * Hud.Y};
		}
		/** The rows of the level that are seen above it, the last one perhaps only in part. */
		int32 RowsAbove(int32 HudHeight) const { return (AtLowerEdge(0, HudHeight).Y + Level.Scale.Y - 1) / Level.Scale.Y; }
		friend bool operator==(const FPlayFit&, const FPlayFit&) = default;
	};

	/** How the levels of several players lie in an area, each as in an area of their own. */
	struct FPartyFit
	{
		/** The same for all of them. */
		FPlayFit View;
		/** The picture that holds all views, and how they stand in it. */
		FScreenFit Canvas = View.Level;
		FViewGrid Grid;

		static FPartyFit Alone(const FPlayFit& Fit) { return {Fit, Fit.Level, {}}; }
		/** Where a player's view lies, in pixels of the canvas. */
		FBox WindowOf(int32 Player) const
		{
			const int32 Across = Canvas.Width / Grid.Across;
			const int32 Down = Canvas.Height / Grid.Down;
			return {Player % Grid.Across * Across + (Across - View.Level.Width) / 2, Player / Grid.Across * Down + (Down - View.Level.Height) / 2, View.Level.Width,
				View.Level.Height};
		}
		friend bool operator==(const FPartyFit&, const FPartyFit&) = default;
	};

	/**
	 * The picture fitted to an area AreaWidth x AreaHeight large: the largest whole scale at which the game's own picture fits
	 * it (with tall pixels the whole pair of scales nearest their shape: 2 by 2, 3 by 4, 5 by 6 and so on), then as much more
	 * of the level on both sides as the view's width allows. A game that has no height of its own fills
	 * the area at the whole scale nearest to its FreeHeight, unless the player wants the original's picture. A pixel that fits only in part is cut off at the area's edges.
	 */
	CARROTUSCORE_API FScreenFit FitScreen(const FScreenShape& Shape, int32 AreaWidth, int32 AreaHeight, EViewWidth View, EPixelShape Pixels);

	/**
	 * A level shown in one shape with a HUD made for another, each as large as it would be with its like. Where the player wants
	 * no more than the original's picture, that is the place both have: the one of the game's own shape.
	 */
	CARROTUSCORE_API FPlayFit FitPlay(const FScreenShape& Own, const FScreenShape& Level, const FScreenShape& Hud, FDisplaySize Area, EViewWidth View, EPixelShape Pixels);

	/** The same for each view of a grid, the shapes being those of a view. No pixel is cut in two there: what is left over stays dark. */
	CARROTUSCORE_API FPartyFit FitParty(
		const FScreenShape& Own, const FScreenShape& Level, const FScreenShape& Hud, FDisplaySize Area, const FViewGrid& Grid, EViewWidth View, EPixelShape Pixels);
}
