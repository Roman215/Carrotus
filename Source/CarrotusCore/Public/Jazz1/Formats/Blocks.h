#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The blocks a level is built of, with the colours of its world. Colours are of 64 shades, as the original's screen took them. */
	struct FBlocks
	{
		static constexpr int32 Count = 240;
		static constexpr int32 Size = 32;
		/** The pixel that shows the sky. */
		static constexpr uint8 SkyPixel = 0x7f;

		FColourSet Colours{};
		/** The colours of the sky from the top of a level down, and what goes on below them. */
		FColourSet Sky{};
		FColourSet LowSky{};
		/** Block after block, each row by row. */
		std::vector<uint8> Pixels;

		std::span<const uint8> Block(int32 Number) const
		{
			constexpr std::size_t Area = std::size_t{Size} * Size;
			return std::span(Pixels).subspan(static_cast<std::size_t>(Number) * Area, Area);
		}
	};

	/** Reads BLOCKS.www. */
	CARROTUSCORE_API TResult<FBlocks> ReadBlocks(std::span<const uint8> Bytes);
}
