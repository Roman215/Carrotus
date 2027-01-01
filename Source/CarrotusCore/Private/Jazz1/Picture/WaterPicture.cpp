#include "Jazz1/Picture/WaterPicture.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Shows what is already drawn in a box as it looks under water. */
		void AddWetRow(const FBox& Box, FFrame& Frame)
		{
			constexpr uint8 WetHalf = 0x80;
			FFrameItem& Row = Frame.Items.emplace_back();
			Row.Kind = EFrameItem::Glass;
			Row.Layer = PlayLayer::InLevel;
			Row.X = Box.X;
			Row.Y = Box.Y;
			Row.Source = {0, 0, Box.Width, Box.Height};
			Row.Ink = {1, 0, 0xff, WetHalf};
		}
	}

	void FWaterPicture::Step(const FPictureContext& C)
	{
		const FBox View = C.View();
		const FBox Now{View.X, C.State.WaterY, View.Width, 1};
		if (Common(Now, View).IsEmpty() || Now.Y < Line)
		{
			Dry = Now;
		}
		else if (C.Output.bViewPut || Now.Y > Line)
		{
			Dry = {};
		}
		else
		{
			Dry = Common(Dry, Now);
		}
		Line = Now.Y;
		for (std::vector<FBox>& Cells : LeftCells)
		{
			std::erase_if(Cells, [&](const FBox& Cell) { return Cell.Y != Line || Common(Cell, View).IsEmpty(); });
		}
		FirstRows.clear();
	}

	void FWaterPicture::AddLine(const FPictureContext& C)
	{
		for (const FBox& Cell : LeftCells[C.State.bOddStep ? 1 : 0])
		{
			AddWetRow(Cell, C.Frame);
		}
		const int32 Left = C.ViewLeft();
		const int32 Right = Left + C.World.ViewWidth;
		if (Dry.IsEmpty())
		{
			AddWetRow({Left, Line, C.World.ViewWidth, 1}, C.Frame);
			return;
		}
		const int32 DryRight = Dry.X + Dry.Width;
		if (Left < Dry.X)
		{
			AddWetRow({Left, Line, Dry.X - Left, 1}, C.Frame);
		}
		if (DryRight < Right)
		{
			AddWetRow({DryRight, Line, Right - DryRight, 1}, C.Frame);
		}
	}

	void FWaterPicture::AddFirstRow(const FPictureContext& C, int32 Cell, int32 Y, int32 CellsWide, int32 Rows)
	{
		// The row it starts with is the first one in sight, and it gets wet one cell further than it reaches.
		const int32 First = std::max(Y, C.ViewTop());
		const FBox Row{Cell * PixelsPerColumn, First, (CellsWide + 1) * PixelsPerColumn, 1};
		if (First == Line && First < Y + Rows && !Common(Row, C.View()).IsEmpty())
		{
			FirstRows.push_back(Row);
		}
	}

	void FWaterPicture::AddFirstRows(const FPictureContext& C)
	{
		std::vector<FBox>& Left = LeftCells[C.State.bOddStep ? 1 : 0];
		for (const FBox& Row : FirstRows)
		{
			AddWetRow(Row, C.Frame);
			const FBox Cell{Row.X + Row.Width - PixelsPerColumn, Row.Y, PixelsPerColumn, 1};
			if (std::none_of(Left.begin(), Left.end(), [&](const FBox& Other) { return Other.X == Cell.X; }))
			{
				Left.push_back(Cell);
			}
		}
	}
}
