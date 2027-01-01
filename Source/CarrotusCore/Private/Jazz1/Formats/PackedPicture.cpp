#include "Jazz1/Formats/PackedPicture.h"

#include "Foundation/LittleEndian.h"

namespace Carrotus::Jazz1
{
	FPackedPicture ReadPackedPicture(FPackedFile& File, std::size_t Bytes)
	{
		if (Bytes < FPackedPicture::HeadSize)
		{
			File.SkipPacked();
			return {};
		}
		std::vector<uint8> All(Bytes);
		File.Packed(All);
		const std::size_t Width = LittleEndian::ReadU16(All, 0);
		const std::size_t Height = LittleEndian::ReadU16(All, 2);
		if (Width * Height > Bytes - FPackedPicture::HeadSize)
		{
			return {};
		}
		const auto First = All.begin() + FPackedPicture::HeadSize;
		return {static_cast<int32>(Width), static_cast<int32>(Height), {First, First + static_cast<std::ptrdiff_t>(Width * Height)}};
	}
}
