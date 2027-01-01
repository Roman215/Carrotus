#pragma once

#include "Foundation/Sha1.h"

#include <array>
#include <initializer_list>
#include <span>
#include <string>

namespace Carrotus::Tests
{
	/** The SHA-1 of values written little-endian in four bytes each, as the oracle writes what the original left. */
	class FOracleDigest
	{
	public:
		void Add(std::initializer_list<int32> Values)
		{
			std::array<uint8, 4> Bytes{};
			for (const int32 Value : Values)
			{
				for (int32 Shift = 0; Shift < 32; Shift += 8)
				{
					Bytes[static_cast<std::size_t>(Shift / 8)] = static_cast<uint8>(static_cast<uint32>(Value) >> Shift);
				}
				Hash.Update(Bytes);
			}
		}

		void AddBytes(std::span<const uint8> Bytes) { Hash.Update(Bytes); }

		std::string Hex() { return FSha1::ToHex(Hash.Finish()); }

	private:
		FSha1 Hash;
	};
}
