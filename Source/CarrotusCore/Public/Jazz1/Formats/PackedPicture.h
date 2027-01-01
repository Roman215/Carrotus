#pragma once

#include "Jazz1/Formats/PackedFile.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** A picture that says its own size, row by row. */
	struct FPackedPicture
	{
		static constexpr std::size_t HeadSize = 4;
		/** The largest there is fills the screen. */
		static constexpr std::size_t MostBytes = HeadSize + 320 * 200;

		int32 Width = 0;
		int32 Height = 0;
		std::vector<uint8> Pixels;

		bool IsEmpty() const { return Pixels.empty(); }
	};

	/** Reads a picture that takes so many bytes at the most once it is unpacked. */
	CARROTUSCORE_API FPackedPicture ReadPackedPicture(FPackedFile& File, std::size_t Bytes = FPackedPicture::MostBytes);
}
