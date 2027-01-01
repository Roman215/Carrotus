#pragma once

#include "Jazz1/Formats/PackedFile.h"

#include <span>

namespace Carrotus::Jazz1
{
	/** The ways a sprite's pixels are kept. Cells are four pixels side by side; what is not given stays as it is in Pixels. */
	struct FSpritePixels
	{
		static constexpr uint8 ClearPixel = 0xfe;

		/** Four planes, each every fourth pixel; one colour is clear. */
		static void ReadPlanes(FPackedFile& File, std::size_t PlaneSize, std::span<int16> Pixels);
		/** A mask per cell, then four planes with only the cells that show anything. */
		static void ReadMasked(FPackedFile& File, std::size_t MaskCount, std::size_t PlaneSize, std::span<int16> Pixels);
	};
}
