#include "Jazz2/Play/RandomNumbers.h"

#include "Foundation/LittleEndian.h"

namespace Carrotus::Jazz2
{
	void FRandomNumbers::Deal(const FTable& Table, uint32 Step)
	{
		for (std::size_t Index = 0; Index < Bytes.size(); ++Index)
		{
			Bytes[Index] = Table[(Step + Index) & 0xff];
		}
		Place = static_cast<uint8>(Step);
	}

	uint32 FRandomNumbers::Next()
	{
		constexpr uint8 Stride = 4;
		constexpr uint8 Lag = 0x30;
		Place = static_cast<uint8>(Place + Stride);
		const uint32 Drawn = LittleEndian::ReadU32(Bytes, static_cast<uint8>(Place - Lag));
		const uint32 Mixed = LittleEndian::ReadU32(Bytes, Place) ^ Drawn;
		for (std::size_t Index = 0; Index < sizeof(Mixed); ++Index)
		{
			Bytes[Place + Index] = static_cast<uint8>(Mixed >> (Index * 8));
		}
		return Drawn;
	}
}
