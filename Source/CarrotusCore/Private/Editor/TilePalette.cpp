#include "Editor/Palettes.h"

#include "Jazz1/Formats/Level.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 Size = FKitTile::Size;
		constexpr int32 Across = FTilePalette::Across;
		/** Between the tiles that stand still and those that move, in their pixels. */
		constexpr int32 Gap = 8;

		int32 RowsOf(int32 Count) { return (Count + Across - 1) / Across; }

		/** Where the tiles lie: first those that are painted, below them those that take turns with others. */
		struct FTilePlan
		{
			const FKit& Kit;

			int32 StillRows() const { return RowsOf(Kit.Painted); }
			int32 Rows() const { return StillRows() + RowsOf(static_cast<int32>(Kit.Tiles.size()) - Kit.FirstAnimated); }
			int32 Height() const { return Rows() * Size + (Rows() > StillRows() ? Gap : 0); }
			int32 TopOf(int32 Row) const { return Row * Size + (Row >= StillRows() ? Gap : 0); }
			int32 RowAt(int32 Y) const { return std::clamp((Y >= StillRows() * Size ? std::max(Y - Gap, StillRows() * Size) : Y) / Size, 0, std::max(Rows() - 1, 0)); }

			/** Nothing for a place that has no tile. */
			std::optional<int32> NumberAt(int32 X, int32 Row) const
			{
				const bool bIsStill = Row < StillRows();
				const int32 Number = bIsStill ? Row * Across + X : Kit.FirstAnimated + (Row - StillRows()) * Across + X;
				const bool bIsThere = X >= 0 && X < Across && Row >= 0 && Number < (bIsStill ? Kit.Painted : static_cast<int32>(Kit.Tiles.size()));
				return bIsThere ? std::optional(Number) : std::nullopt;
			}
			FCell PlaceOf(int32 Number) const
			{
				const bool bIsStill = Number < Kit.Painted;
				const int32 Place = bIsStill ? Number : Number - Kit.FirstAnimated;
				return {Place % Across, Place / Across + (bIsStill ? 0 : StillRows())};
			}
		};

		/** Where a brush was taken from the palette, or could have been. */
		std::optional<FBox> PlaceOfBrush(const FTilePlan& Plan, const FBrush& Brush)
		{
			const int32 First = Plan.Kit.NumberOf(Brush.Tiles.front());
			if (Plan.Kit.TileOf(Brush.Tiles.front()) == nullptr)
			{
				return std::nullopt;
			}
			const FCell Corner = Plan.PlaceOf(First);
			for (int32 Y = 0; Y < Brush.Height; ++Y)
			{
				for (int32 X = 0; X < Brush.Width; ++X)
				{
					const uint32 Tile = Brush.Tiles[Brush.PlaceOf(X, Y)];
					if (Plan.NumberAt(Corner.X + X, Corner.Y + Y) != Plan.Kit.NumberOf(Tile) || Plan.Kit.IsFlipped(Tile))
					{
						return std::nullopt;
					}
				}
			}
			return FBox{Corner.X, Corner.Y, Brush.Width, Brush.Height};
		}

		FBrush BrushOf(const FTilePlan& Plan, const FBox& Cells, uint32 With)
		{
			FBrush Brush;
			Brush.Width = Cells.Width;
			Brush.Height = Cells.Height;
			Brush.Tiles.clear();
			for (int32 Y = 0; Y < Cells.Height; ++Y)
			{
				for (int32 X = 0; X < Cells.Width; ++X)
				{
					const std::optional<int32> Number = Plan.NumberAt(Cells.X + X, Cells.Y + Y);
					Brush.Tiles.push_back((Number ? static_cast<uint32>(*Number) : Plan.Kit.Air) | With);
				}
			}
			return Brush;
		}
	}

	void FTilePalette::Step(const FPaletteContext& C, const FBox& Box, int32 Zoom)
	{
		constexpr std::string_view Holder = "tiles";
		FUi& Ui = C.Ui;
		FUiPainter& Painter = Ui.Painter();
		const FTilePlan Plan{C.Kit};
		const int32 Scale = Painter.Scale();
		Ui.Field(Box);
		const FBox Inner{Box.X + 1, Box.Y + 1, Box.Width - 2, Box.Height - 2};
		const FBox Shown = Ui.ScrollArea("tile bar", Inner, C.View.TileScroll, Plan.Height() * Zoom / Scale, Size * Zoom / Scale);
		const int32 Top = C.View.TileScroll.At * Scale / Zoom;
		const FCell At{(Ui.Hand().DisplayX() - Shown.X * Scale) / Zoom / Size, Plan.RowAt((Ui.Hand().DisplayY() - Shown.Y * Scale) / Zoom + Top)};
		const bool bIsOver = Ui.IsOver(Shown) && Plan.NumberAt(At.X, At.Y).has_value();
		if (bIsOver && Ui.Hand().IsPressed(EPress::Main))
		{
			From = At;
			Ui.Hold(Holder);
			C.View.Tool = C.View.Tool == ETool::Fill || C.View.Tool == ETool::Box ? C.View.Tool : ETool::Brush;
		}
		if (From && !Ui.Holds(Holder))
		{
			From.reset();
		}
		if (From)
		{
			const FCell To{std::clamp(At.X, 0, Across - 1), At.Y};
			C.View.Brush = BrushOf(Plan, CellsFromTo(*From, To), C.View.bDarkSky && C.Kit.DarkSky ? Jazz1::Tile::DarkSky : 0u);
		}

		Painter.Push(Shown, Zoom, 0, Top);
		const int32 LastRow = std::min(Plan.RowAt(Top + Shown.Height * Scale / Zoom), Plan.Rows() - 1);
		for (int32 Row = Plan.RowAt(Top); Row <= LastRow; ++Row)
		{
			for (int32 X = 0; X < Across; ++X)
			{
				if (const std::optional<int32> Number = Plan.NumberAt(X, Row))
				{
					const FKitImages::FImage& Image = C.Images.Tile(*Number);
					Painter.Image(Image.Image, X * Size, Plan.TopOf(Row), Image.Ink);
				}
			}
		}
		const auto OutlineOf = [&](const FBox& Cells, uint8 Number)
		{
			const int32 Y = Plan.TopOf(Cells.Y);
			const FBox Around{Cells.X * Size, Y, Cells.Width * Size, Plan.TopOf(Cells.Y + Cells.Height - 1) + Size - Y};
			Painter.Outline({Around.X + 1, Around.Y + 1, Around.Width - 2, Around.Height - 2}, Shade::Black);
			Painter.Outline(Around, Number);
		};
		if (const std::optional<FBox> Place = PlaceOfBrush(Plan, C.View.Brush))
		{
			OutlineOf(*Place, Shade::OrangeLight);
		}
		if (bIsOver)
		{
			OutlineOf({At.X, At.Y, 1, 1}, Shade::White);
		}
		Painter.Pop();
	}
}
