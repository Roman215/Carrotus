#include "Jazz2/Picture/LightCells.h"

namespace Carrotus::Jazz2
{
	void FLightCells::Fit(int32 Width, int32 Height, uint8 Light)
	{
		if (LastColumn == Width / CellSize + 2 * Margin && LastRow == Height / CellSize + 2 * Margin)
		{
			return;
		}
		LastColumn = Width / CellSize + 2 * Margin;
		LastRow = Height / CellSize + 2 * Margin;
		Stride = Before + LastColumn + 1;
		Cells.assign(static_cast<std::size_t>(Stride * (LastRow + 1)), Light);
	}

	/** Each cell becomes the middle of itself and its four neighbours, of which two are blurred already. */
	void FLightCells::Blur()
	{
		const auto BlurOne = [this](int32 Column, int32 Row)
		{
			uint8* const Cell = &At(Column, Row);
			const int32 Middle = (Cell[0] + Cell[-1] + Cell[1] + Cell[-Stride] + Cell[Stride]) / 5;
			*Cell = static_cast<uint8>(Middle > Day - 5 && Middle < Day + 4 ? Day : Middle);
		};
		for (int32 Row = 1; Row < LastRow; ++Row)
		{
			for (int32 Column = Row == 1 ? 1 : -1; Column <= LastColumn - 2; ++Column)
			{
				BlurOne(Column, Row);
			}
		}
	}

	void FLightCells::Show(FFrameView& View) const
	{
		FFrameLight& Shown = View.Light;
		Shown.Across = (View.Window.Width + CellSize - 1) / CellSize + 1;
		const int32 Down = (View.Window.Height + CellSize - 1) / CellSize + 1;
		Shown.Corners.clear();
		Shown.Corners.reserve(static_cast<std::size_t>(Shown.Across * Down));
		for (int32 Row = Margin; Row < Margin + Down; ++Row)
		{
			const uint8* const Cell = Cells.data() + Row * Stride + Before + Margin;
			Shown.Corners.insert(Shown.Corners.end(), Cell, Cell + Shown.Across);
		}
		if (std::ranges::all_of(Shown.Corners, [](uint8 Corner) { return Corner == Day; }))
		{
			Shown = {};
		}
	}
}
