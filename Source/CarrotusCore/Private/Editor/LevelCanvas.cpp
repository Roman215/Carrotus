#include "Editor/LevelCanvas.h"

#include "Jazz1/Formats/Level.h"

#include <algorithm>
#include <string>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 Size = FKitTile::Size;

		int32 FloorOf(int32 Value, int32 By) { return Value >= 0 ? Value / By : -((By - 1 - Value) / By); }

		/** By group, for things that have no picture. */
		constexpr std::array GroupShades{Shade::Red, Shade::OrangeDark, Shade::Purple, Shade::BlueDark, Shade::GreenDark, Shade::Dark, Shade::YellowDark};

		/** Where a layer lies while the one of play is seen from X and Y in a window of this size, as the second game has it. */
		FCell PlaceOf(const FTileLayer& Layer, int32 X, int32 Y, int32 Across, int32 Down)
		{
			constexpr int32 DrawnForWidth = 320;
			constexpr int32 DrawnForHeight = 200;
			const int32 MoreAcross = (Across - DrawnForWidth) / 2;
			const int32 MoreDown = (Down - DrawnForHeight) / 2;
			const auto At = [](int32 Speed, int32 Place) { return static_cast<int32>(static_cast<int64>(Speed) * Place >> 16); };
			return {(Layer.bMovesX ? 0 : At(Layer.SpeedX, X + MoreAcross)) - MoreAcross,
				(Layer.bMovesY ? 0 : At(Layer.SpeedY, Y + MoreDown)) - (Layer.bEndsWithView ? 2 * MoreDown : MoreDown)};
		}

		int32 Wrapped(int32 Cell, int32 Count, bool bRepeats)
		{
			return bRepeats && Count > 0 ? (Cell % Count + Count) % Count : Cell;
		}
	}

	FCell FLevelCanvas::CellAtPointer() const
	{
		const int32 Scale = Ui.Painter().Scale();
		const int32 X = View.X + FloorOf(Ui.Hand().DisplayX() - Window.X * Scale, View.Zoom);
		const int32 Y = View.Y + FloorOf(Ui.Hand().DisplayY() - Window.Y * Scale, View.Zoom);
		return {FloorOf(X, Size), FloorOf(Y, Size)};
	}

	void FLevelCanvas::KeepInSight()
	{
		// A little of what is outside, so that nothing of the edge lies under the page's own.
		constexpr int32 Beyond = Size;
		const FTileLayer& Layer = Drawing.Layers[View.Layer];
		const auto Kept = [](int32 Place, int32 Whole, int32 Seen)
		{
			return Whole + 2 * Beyond <= Seen ? (Whole - Seen) / 2 : std::clamp(Place, -Beyond, Whole + Beyond - Seen);
		};
		View.X = Kept(View.X, Layer.Width * Size, Across());
		View.Y = Kept(View.Y, Layer.Height * Size, Down());
	}

	void FLevelCanvas::ZoomBy(int32 Change)
	{
		constexpr int32 Largest = 8;
		const int32 Scale = Ui.Painter().Scale();
		const bool bIsOver = Ui.IsOver(Window);
		const int32 X = (bIsOver ? Ui.Hand().DisplayX() - Window.X * Scale : Window.Width * Scale / 2);
		const int32 Y = (bIsOver ? Ui.Hand().DisplayY() - Window.Y * Scale : Window.Height * Scale / 2);
		const int32 PlaceX = View.X + X / View.Zoom;
		const int32 PlaceY = View.Y + Y / View.Zoom;
		View.Zoom = std::clamp(View.Zoom + Change, 1, Largest);
		View.X = PlaceX - X / View.Zoom;
		View.Y = PlaceY - Y / View.Zoom;
		KeepInSight();
	}

	void FLevelCanvas::PaintSky() const
	{
		// It is told for each 256th of the level's height.
		constexpr int32 Bands = 256;
		FUiPainter& Painter = Ui.Painter();
		const FTileLayer& Play = Drawing.PlayLayer();
		const int32 Height = std::max(Play.Height * Size / Bands, 1);
		Painter.Push(Window, View.Zoom, View.X, View.Y);
		if (View.Layer == Drawing.Play)
		{
			const int32 Last = std::min((View.Y + Down()) / Height, Bands - 1);
			for (int32 Band = std::max(View.Y / Height, 0); Band <= Last;)
			{
				int32 End = Band + 1;
				while (End <= Last && Kit.Sky[static_cast<std::size_t>(End)] == Kit.Sky[static_cast<std::size_t>(Band)])
				{
					++End;
				}
				Painter.Fill({0, Band * Height, Play.Width * Size, std::min((End - Band) * Height, Play.Height * Size - Band * Height)}, static_cast<uint8>(Band), UiColours::Sky);
				Band = End;
			}
		}
		else
		{
			const FTileLayer& Layer = Drawing.Layers[View.Layer];
			Painter.Fill({0, 0, Layer.Width * Size, Layer.Height * Size}, Shade::PanelDark);
		}
		Painter.Pop();
	}

	void FLevelCanvas::PaintLayer(std::size_t Index, bool bFaint) const
	{
		const FTileLayer& Layer = Drawing.Layers[Index];
		if (!Layer.IsThere() || Layer.Width == 0)
		{
			return;
		}
		const bool bIsOwn = Index == View.Layer;
		const FCell Corner = bIsOwn ? FCell{View.X, View.Y} : PlaceOf(Layer, View.X, View.Y, Across(), Down());
		FUiPainter& Painter = Ui.Painter();
		Painter.Push(Window, View.Zoom, Corner.X, Corner.Y);
		const int32 LastX = FloorOf(Corner.X + Across(), Size);
		const int32 LastY = FloorOf(Corner.Y + Down(), Size);
		for (int32 Y = FloorOf(Corner.Y, Size); Y <= LastY; ++Y)
		{
			for (int32 X = FloorOf(Corner.X, Size); X <= LastX; ++X)
			{
				const FCell Cell{Wrapped(X, Layer.Width, Layer.bRepeatsX && !bIsOwn), Wrapped(Y, Layer.Height, Layer.bRepeatsY && !bIsOwn)};
				if (!Layer.Has(Cell))
				{
					continue;
				}
				const uint32 Tile = Layer.At(Cell);
				const int32 Number = Kit.NumberOf(Tile);
				if (Kit.DarkSky && (Tile & Jazz1::Tile::DarkSky) != 0)
				{
					Painter.Fill({X * Size, Y * Size, Size, Size}, *Kit.DarkSky, UiColours::Kit);
				}
				if (Kit.TileOf(Tile) == nullptr)
				{
					continue;
				}
				const FKitImages::FImage& Image = Images.Tile(Number);
				FInk Ink = Image.Ink;
				if (bFaint)
				{
					Ink.Own = 1;
					Ink.Below = 3;
				}
				Painter.Image(Image.Image, X * Size, Y * Size, Ink, {}, Kit.IsFlipped(Tile));
			}
		}
		Painter.Pop();
	}

	void FLevelCanvas::PaintLabel(const FThingKind* Kind, uint32 Thing, FCell At, bool bFaint) const
	{
		FUiPainter& Painter = Ui.Painter();
		const FBox Box{At.X * Size + 1, At.Y * Size + 1, Size - 2, Size - 2};
		const uint8 Number = Kind != nullptr ? GroupShades[static_cast<std::size_t>(Kind->Group)] : Shade::Dark;
		Painter.Tint(Box, Number, bFaint ? 1 : 3);
		Painter.Outline(Box, Shade::Black);
		const std::array<std::string, 2> Words = Kind != nullptr ? Kind->Label : std::array<std::string, 2>{"Event", std::to_string(Thing & 0xff)};
		int32 Y = Box.Y + (Words[1].empty() ? 11 : 6);
		for (const std::string& Word : Words)
		{
			Painter.WriteShaded(Word, Box.X + (Box.Width - Painter.WidthOf(Word)) / 2, Y, Shade::White);
			Y += 10;
		}
	}

	void FLevelCanvas::PaintThing(uint32 Thing, FCell At, bool bFaint) const
	{
		const FThingKind* const Kind = Kit.KindOf(Thing);
		const FKitImages::FImage Image = Kind != nullptr ? Images.Thing(*Kind) : FKitImages::FImage{};
		if (Thing == StartThing)
		{
			Ui.Painter().Icon(EIcon::Start, At.X * Size + 8, At.Y * Size + 14, bFaint);
			Ui.Painter().WriteShaded("Start", At.X * Size + 4, At.Y * Size + 5, Shade::White);
			return;
		}
		if (Image.Image == FFrameItem::None)
		{
			PaintLabel(Kind, Thing, At, bFaint);
			return;
		}
		FInk Ink = Image.Ink;
		if (bFaint)
		{
			Ink.Own = 2;
			Ink.Below = 2;
		}
		Ui.Painter().Image(Image.Image, At.X * Size + Kind->Picture.X, At.Y * Size + Kind->Picture.Y, Ink);
	}

	void FLevelCanvas::PaintGrid() const
	{
		const FTileLayer& Layer = Drawing.Layers[View.Layer];
		FUiPainter& Painter = Ui.Painter();
		for (int32 X = std::max(FloorOf(View.X, Size), 0); X <= std::min(FloorOf(View.X + Across(), Size), Layer.Width); ++X)
		{
			Painter.Tint({X * Size, 0, 1, Layer.Height * Size}, Shade::White, X % 10 == 0 ? 2 : 1);
		}
		for (int32 Y = std::max(FloorOf(View.Y, Size), 0); Y <= std::min(FloorOf(View.Y + Down(), Size), Layer.Height); ++Y)
		{
			Painter.Tint({0, Y * Size, Layer.Width * Size, 1}, Shade::White, Y % 10 == 0 ? 2 : 1);
		}
	}

	void FLevelCanvas::PaintOverlays() const
	{
		FUiPainter& Painter = Ui.Painter();
		const FTileLayer& Layer = Drawing.Layers[View.Layer];
		// Pictures reach out of their cells: those of some beyond the window are seen in it.
		constexpr int32 Reach = 5;
		const int32 FirstX = std::max(FloorOf(View.X, Size), 0);
		const int32 FirstY = std::max(FloorOf(View.Y, Size), 0);
		const int32 LastX = std::min(FloorOf(View.X + Across(), Size), Layer.Width - 1);
		const int32 LastY = std::min(FloorOf(View.Y + Down(), Size), Layer.Height - 1);
		Painter.Push(Window, View.Zoom, View.X, View.Y);
		if (View.bShowsSolid)
		{
			FInk Ink = FInk::Clearing(0);
			Ink.Keep = 0;
			Ink.Set = Shade::Red;
			Ink.Own = 2;
			Ink.Below = 2;
			for (int32 Y = FirstY; Y <= LastY; ++Y)
			{
				for (int32 X = FirstX; X <= LastX; ++X)
				{
					const uint32 Tile = Layer.At({X, Y});
					if (Kit.TileOf(Tile) != nullptr)
					{
						Painter.Image(Images.Solid(Kit.NumberOf(Tile)), X * Size, Y * Size, Ink, {}, Kit.IsFlipped(Tile));
					}
				}
			}
		}
		if (View.Layer == Drawing.Play)
		{
			if (Drawing.Settings.Water)
			{
				Painter.Tint({0, *Drawing.Settings.Water, Layer.Width * Size, Layer.Height * Size - *Drawing.Settings.Water}, Shade::Blue, 1);
				Painter.Fill({0, *Drawing.Settings.Water, Layer.Width * Size, 1}, Shade::BlueLight);
			}
			for (int32 Y = std::max(FirstY - Reach, 0); View.bShowsThings && Y <= std::min(LastY + Reach, Layer.Height - 1); ++Y)
			{
				for (int32 X = std::max(FirstX - Reach, 0); X <= std::min(LastX + Reach, Layer.Width - 1); ++X)
				{
					if (const uint32 Thing = ThingIn(Drawing, {X, Y}); Thing != 0)
					{
						PaintThing(Thing, {X, Y});
					}
				}
			}
		}
		if (View.bShowsGrid)
		{
			PaintGrid();
		}
		Painter.Pop();
	}

	void FLevelCanvas::Paint() const
	{
		Ui.Painter().Fill(Window, Shade::Field);
		PaintSky();
		if (View.Layer == Drawing.Play && View.bShowsOthers)
		{
			for (std::size_t Behind = Drawing.Layers.size(); Behind-- > Drawing.Play + 1;)
			{
				PaintLayer(Behind, false);
			}
		}
		PaintLayer(View.Layer, false);
		PaintOverlays();
		if (View.Layer == Drawing.Play && View.bShowsOthers)
		{
			for (std::size_t Before = Drawing.Play; Before-- > 0;)
			{
				PaintLayer(Before, false);
			}
		}
	}

	void FLevelCanvas::OutlineCells(const FBox& Cells, uint8 Number) const
	{
		const FBox Box{Cells.X * Size, Cells.Y * Size, Cells.Width * Size, Cells.Height * Size};
		Ui.Painter().Outline({Box.X - 1, Box.Y - 1, Box.Width + 2, Box.Height + 2}, Shade::Black);
		Ui.Painter().Outline(Box, Number);
	}

	void FLevelCanvas::PaintBrush(const FBrush& Brush, FCell At) const
	{
		for (int32 Y = 0; Y < Brush.Height; ++Y)
		{
			for (int32 X = 0; X < Brush.Width; ++X)
			{
				const uint32 Tile = Brush.Tiles[Brush.PlaceOf(X, Y)];
				if (Kit.TileOf(Tile) != nullptr)
				{
					const FKitImages::FImage& Image = Images.Tile(Kit.NumberOf(Tile));
					FInk Ink = Image.Ink;
					Ink.Own = 3;
					Ink.Below = 1;
					Ui.Painter().Image(Image.Image, (At.X + X) * Size, (At.Y + Y) * Size, Ink, {}, Kit.IsFlipped(Tile));
				}
				if (!Brush.Things.empty() && Brush.Things[Brush.PlaceOf(X, Y)] != 0)
				{
					PaintThing(Brush.Things[Brush.PlaceOf(X, Y)], {At.X + X, At.Y + Y}, true);
				}
			}
		}
		OutlineCells({At.X, At.Y, Brush.Width, Brush.Height}, Shade::White);
	}
}
