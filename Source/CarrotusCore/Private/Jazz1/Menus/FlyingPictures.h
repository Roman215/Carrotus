#pragma once

#include "Jazz1/Menus/MenuDrawing.h"

#include <string_view>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A picture that is drawn at any size, as things among the stars are: 0 is where it has nothing. */
	struct FFlyingPicture
	{
		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;
	};

	/** A line of text by itself, in the font's own numbers, as high as Height. */
	FFlyingPicture MakeFlyingText(const FFont& Font, std::string_view Text, int32 Height, ELetters Letters = ELetters::Mixed, int32 Spacing = 0);

	/** The numbers a line has among the stars of the original's, whose colours all planets have. */
	FFlyingPicture MakeTravelLine(const FFont& Font, std::string_view Text);

	struct FFlyingPlace
	{
		int32 MiddleX = FMenuPage::Width / 2;
		int32 MiddleY = FMenuPage::Height / 2;
		int32 Width = 0;
		int32 Height = 0;
	};
	/** An even number of columns of it; what it has nothing in covers what is behind, or not. */
	void DrawFlying(FMenuPage& Page, const FFlyingPicture& Picture, const FFlyingPlace& Place, bool bIsClear);
}
