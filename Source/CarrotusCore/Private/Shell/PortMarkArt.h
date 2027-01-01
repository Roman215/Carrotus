#pragma once

#include "Foundation/Types.h"

#include <span>

namespace Carrotus
{
	/** The port's name, drawn for the title of one of the games. */
	struct FPortMarkArt
	{
		int32 Width;
		int32 Height;
		/** The first numbers', red, green and blue; number 0 is clear. */
		std::span<const uint8> Colours;
		/** Its rows of colour numbers in a zlib stream. */
		std::span<const uint8> Pixels;
	};

	extern const FPortMarkArt FirstGameMark;
	extern const FPortMarkArt SecondGameMark;
}
