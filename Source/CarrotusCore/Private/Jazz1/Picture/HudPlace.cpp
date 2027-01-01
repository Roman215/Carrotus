#include "Jazz1/Picture/HudPlace.h"

namespace Carrotus::Jazz1
{
	int32 RowsOfLevel(const FPlayFit& Fit, bool bHasPanel)
	{
		if (!bHasPanel)
		{
			return Fit.Level.Height;
		}
		if (!Fit.HasOwnHud())
		{
			return Fit.Level.Height - PanelRows;
		}
		return Fit.RowsAbove(PanelRows);
	}

	FHudPlace PlaceHud(const FPlayFit& Fit, const FPlayWorld& World, bool bHasPanel)
	{
		const int32 Rows = bHasPanel ? PanelRows : 0;
		FHudPlace Place;
		Place.Whole = {0, 0, World.ViewWidth, World.ViewHeight + Rows};
		if (Fit.HasOwnHud())
		{
			Place.Scale = Fit.Hud;
			Place.Whole = Fit.Seen;
		}
		const FPixelScale Pixel = Place.Pixel();
		const int32 Width = PictureWidth * Pixel.X;
		const int32 Left = Place.Whole.X + (Place.Whole.Width - Width) / 2;
		const int32 PanelTop = Place.Whole.Y + Place.Whole.Height - Rows * Pixel.Y;
		Place.Screen = {Left, Place.Whole.Y, Width, PanelTop - Place.Whole.Y};
		Place.Panel = {Left, PanelTop, Width, Rows * Pixel.Y};
		return Place;
	}
}
