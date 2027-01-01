#pragma once

#include "Foundation/Types.h"
#include "Presentation/FrameView.h"

#include <algorithm>
#include <vector>

namespace Carrotus::Jazz2
{
	/** How bright a view is, cell by cell, with some cells beyond its edges. */
	class FLightCells
	{
	protected:
		static constexpr int32 Day = FFrameLight::Full;
		static constexpr int32 Most = FFrameLight::Most;
		/** Cells beyond the view to the left and above. */
		static constexpr int32 Margin = 2;
		static constexpr int32 CellSize = FFrameLight::CellSize;

		/** Begins with one light in all cells where they do not fit the view yet. */
		void Fit(int32 Width, int32 Height, uint8 Light);
		bool IsInside(int32 Column, int32 Row) const { return Column >= 0 && Column <= LastColumn && Row >= 0 && Row <= LastRow; }
		uint8& At(int32 Column, int32 Row) { return Cells[static_cast<std::size_t>(Row * Stride + Before + Column)]; }
		/** Goes through the rows of a disc as the original does, some of them twice: Fill(cell). */
		template <typename TFill>
		void EachInDisc(int32 Column, int32 Row, int32 Radius, TFill Fill);
		template <typename TFill>
		void EachOnCircle(int32 Column, int32 Row, int32 Radius, TFill Fill);
		void Blur();
		void Show(FFrameView& View) const;

		std::vector<uint8> Cells;
		int32 LastColumn = -1;
		int32 LastRow = -1;

	private:
		/** The blur of a row begins a cell before it, which looks at one more. */
		static constexpr int32 Before = 2;

		int32 Stride = 0;
	};

	template <typename TFill>
	void FLightCells::EachOnCircle(int32 Column, int32 Row, int32 Radius, TFill Fill)
	{
		int32 Far = Radius;
		int32 Sum = 0;
		int32 Back = -2 * (Radius + 1);
		int32 Limit = 2 * (Radius + 1);
		if (Column + Radius < 0 || Column - Radius > LastColumn || Row + Radius < 0 || Row - Radius > LastRow)
		{
			return;
		}
		for (int32 Near = 0; 2 * Near + 1 <= Limit; ++Near)
		{
			Fill(Row + Far, Near);
			Fill(Row - Far, Near);
			Fill(Row - Near, Far);
			Fill(Row + Near, Far);
			Sum += 2 * Near + 1;
			if (Sum > Radius)
			{
				Sum += Back;
				Back += 2;
				Limit -= 2;
				--Far;
			}
		}
	}

	template <typename TFill>
	void FLightCells::EachInDisc(int32 Column, int32 Row, int32 Radius, TFill Fill)
	{
		EachOnCircle(Column, Row, Radius, [&](int32 At, int32 Reach)
		{
			for (int32 Each = std::max(Column - Reach, 0); At >= 0 && At <= LastRow && Each <= std::min(Column + Reach, LastColumn); ++Each)
			{
				uint8& Cell = this->At(Each, At);
				Cell = static_cast<uint8>(Fill(Cell));
			}
		});
	}
}
