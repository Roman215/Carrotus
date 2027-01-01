#include "Foundation/Crc32.h"

#include <array>

namespace Carrotus
{
	namespace
	{
		constexpr std::array<uint32, 256> MakeTable()
		{
			constexpr uint32 Polynomial = 0xedb88320;
			std::array<uint32, 256> Table{};
			for (uint32 Index = 0; Index < Table.size(); ++Index)
			{
				uint32 Value = Index;
				for (int32 Bit = 0; Bit < 8; ++Bit)
				{
					Value = (Value & 1) != 0 ? Value >> 1 ^ Polynomial : Value >> 1;
				}
				Table[Index] = Value;
			}
			return Table;
		}

		constexpr std::array<uint32, 256> Table = MakeTable();
	}

	uint32 Crc32(std::span<const uint8> Bytes, uint32 Before)
	{
		uint32 Value = ~Before;
		for (const uint8 Byte : Bytes)
		{
			Value = Table[(Value ^ Byte) & 0xff] ^ Value >> 8;
		}
		return ~Value;
	}
}
