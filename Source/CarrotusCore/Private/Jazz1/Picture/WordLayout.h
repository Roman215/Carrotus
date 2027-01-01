#pragma once

#include "Jazz1/Formats/Sprites.h"

#include <string_view>

namespace Carrotus::Jazz1
{
	inline constexpr int32 NoLetter = -1;

	/** The sprite of a letter, a digit or the percent sign. Everything else is a space, and none. */
	int32 LetterOf(char Character);
	/** In pixels, as all of these. */
	int32 LetterWidth(const FSpriteSet& Sprites, int32 Letter);
	int32 WidthOf(const FSpriteSet& Sprites, std::string_view Text);
	/** Where a text begins that stands in the middle of the original's screen. */
	int32 StartOfCentred(const FSpriteSet& Sprites, std::string_view Text);
}
