#include "Jazz1/Formats/Blocks.h"

#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		void ReadColours(FPackedFile& File, FColourSet& Colours)
		{
			std::array<uint8, sizeof(FColourSet)> Parts{};
			File.Packed(Parts);
			for (std::size_t Index = 0; Index < Parts.size(); ++Index)
			{
				Colours[Index / 3][Index % 3] = Parts[Index];
			}
		}
	}

	TResult<FBlocks> ReadBlocks(std::span<const uint8> Bytes)
	{
		constexpr uint16 Mark = 0x6b6f;
		constexpr std::size_t GroupSize = 60;

		FBlocks Blocks;
		FPackedFile File(Bytes);
		ReadColours(File, Blocks.Colours);
		ReadColours(File, Blocks.Sky);
		ReadColours(File, Blocks.LowSky);
		// Each of the two leaves its last colour to the other.
		Blocks.Sky[0xff] = Blocks.LowSky[0];
		Blocks.LowSky[0xff] = Blocks.Sky[0];
		constexpr std::size_t Area = std::size_t{FBlocks::Size} * FBlocks::Size;
		Blocks.Pixels.resize(FBlocks::Count * Area);
		for (std::size_t Number = 0; Number < FBlocks::Count; ++Number)
		{
			// A world with fewer blocks leaves out the last groups.
			if (Number % GroupSize == 0 && File.U16() != Mark)
			{
				break;
			}
			File.Packed(std::span(Blocks.Pixels).subspan(Number * Area, Area));
		}
		if (File.HasFailed())
		{
			return MakeError("the blocks end too soon");
		}
		return Blocks;
	}
}
