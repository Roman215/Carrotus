#include "Support/MadeUpBytes.h"

#include <algorithm>

namespace Carrotus::Tests
{
	FBytes& FBytes::Zeros(std::size_t Count)
	{
		All.resize(All.size() + Count);
		return *this;
	}

	FBytes& FBytes::Text(std::string_view Letters)
	{
		All.insert(All.end(), Letters.begin(), Letters.end());
		return *this;
	}

	FBytes& FBytes::Add(const FBytes& Other)
	{
		All.insert(All.end(), Other.All.begin(), Other.All.end());
		return *this;
	}

	FBytes& FBytes::Put(uint32 Value, int32 Size)
	{
		for (int32 Index = 0; Index < Size; ++Index)
		{
			All.push_back(static_cast<uint8>(Value >> 8 * Index));
		}
		return *this;
	}

	FBytes Stored(std::span<const uint8> Bytes)
	{
		constexpr std::size_t MostInBlock = 0xffff;
		constexpr uint32 AdlerPrime = 65521;
		uint32 Low = 1;
		uint32 High = 0;
		for (const uint8 Byte : Bytes)
		{
			Low = (Low + Byte) % AdlerPrime;
			High = (High + Low) % AdlerPrime;
		}
		FBytes Out;
		Out.U8(0x78).U8(0x01);
		while (!Bytes.empty())
		{
			const std::size_t Count = std::min(Bytes.size(), MostInBlock);
			Out.U8(Count == Bytes.size() ? 1 : 0).U16(static_cast<uint32>(Count)).U16(~static_cast<uint32>(Count));
			Out.All.insert(Out.All.end(), Bytes.begin(), Bytes.begin() + static_cast<std::ptrdiff_t>(Count));
			Bytes = Bytes.subspan(Count);
		}
		return Out.U8(High >> 8).U8(High).U8(Low >> 8).U8(Low);
	}
}
