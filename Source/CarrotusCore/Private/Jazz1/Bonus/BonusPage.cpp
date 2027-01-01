#include "Jazz1/Bonus/BonusPage.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	void FBonusPage::SetMargin(int32 InMargin)
	{
		if (InMargin == Margin && !Pixels.empty())
		{
			return;
		}
		const FBonusPage Old = std::move(*this);
		Margin = InMargin;
		RowLength = Width + 2 * Margin + HiddenColumns;
		Pixels.assign(static_cast<std::size_t>((Height + 2 * SpareRows) * RowLength), 0);
		if (!Old.Pixels.empty())
		{
			for (int32 Row = 0; Row < Height; ++Row)
			{
				std::copy_n(Old.At(0, Row), Width, At(0, Row));
			}
		}
	}
}
