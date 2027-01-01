#pragma once

#include "Foundation/Types.h"

#include <span>

namespace Carrotus::Guests
{
	/** All that is seen of a hero in the first game's bonus stages, drawn for the port: a sheet of cells, each by its picture's number. */
	struct FBonusArt
	{
		static constexpr int32 CellWidth = 74;
		static constexpr int32 CellHeight = 88;
		static constexpr int32 CellsAcross = 8;
		static constexpr int32 CellsDown = 6;
		static constexpr std::size_t PixelCount = std::size_t{CellWidth} * CellHeight * CellsAcross * CellsDown;

		/** The hero's own colours, red, green and blue in 256 shades. */
		std::span<const uint8> Colours;
		/** The sheet's rows of colour numbers in a zlib stream; 0 lets through what is behind. */
		std::span<const uint8> Pixels;
	};

	extern const FBonusArt BonusSpaz;
	extern const FBonusArt BonusLori;
}
