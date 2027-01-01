#pragma once

#include "Foundation/Types.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** A page of the screen as the original keeps it: a little wider than what is seen, so that what leaves it turns up elsewhere. */
	class FBonusPage
	{
	public:
		static constexpr int32 Height = 200;
		/** Room above and below for what reaches out of the picture. */
		static constexpr int32 SpareRows = 24;
		static constexpr int32 HiddenColumns = 16;

		/** Shows Margin columns more than the original on both sides. Keeps what the original's part shows. */
		void SetMargin(int32 InMargin);

		/** The pixel of a column and a row of the original's picture. */
		uint8* At(int32 Column, int32 Row) { return Pixels.data() + Place(Column, Row); }
		const uint8* At(int32 Column, int32 Row) const { return Pixels.data() + Place(Column, Row); }
		/** From one row to the next. */
		int32 Stride() const { return RowLength; }
		int32 FirstColumn() const { return -Margin; }
		/** The end of what is seen of a row, and of all there is of it. */
		int32 SeenEnd() const { return Width + Margin; }
		int32 RowEnd() const { return SeenEnd() + HiddenColumns; }
		/** The first column that can be drawn to. On the original's page there are more, at the end of the row above. */
		int32 FirstDrawnColumn() const { return Margin == 0 ? -SpareColumns : -Margin; }

	private:
		static constexpr int32 Width = 320;
		static constexpr int32 SpareColumns = 64;

		std::size_t Place(int32 Column, int32 Row) const
		{
			return static_cast<std::size_t>((Row + SpareRows) * RowLength + Margin + Column);
		}

		int32 Margin = 0;
		int32 RowLength = 0;
		std::vector<uint8> Pixels;
	};
}
