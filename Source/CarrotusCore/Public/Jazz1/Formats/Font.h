#pragma once

#include "Foundation/Result.h"
#include "Jazz1/Formats/PackedPicture.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** An alphabet of the scenes and menus. Its letters are in an order of the game's own, which the scenes' texts are written in. */
	struct FFont
	{
		static constexpr std::size_t LetterCount = 128;

		/** How wide a letter without a picture is, and how far below a line the next one stands. */
		uint8 SpaceWidth = 0;
		uint8 LineHeight = 0;
		/** Colour 0 is clear. */
		std::array<FPackedPicture, LetterCount> Letters;

		/** How far on the next letter stands. */
		int32 Advance(uint8 Letter) const
		{
			const bool bHasPicture = Letter < LetterCount && !Letters[Letter].IsEmpty();
			return bHasPicture ? Letters[Letter].Width + 1 : SpaceWidth;
		}
	};

	/** Reads one of the files *.0FN. */
	CARROTUSCORE_API TResult<FFont> ReadFont(std::span<const uint8> Bytes);
}
