#pragma once

#include "Foundation/Types.h"

#include <cstddef>
#include <span>
#include <string_view>
#include <vector>

namespace Carrotus::Tests
{
	/** A made-up file's bytes, put one after another, numbers with their lowest first. */
	struct FBytes
	{
		std::vector<uint8> All;

		FBytes& U8(uint32 Value) { return Put(Value, 1); }
		FBytes& U16(uint32 Value) { return Put(Value, 2); }
		FBytes& U32(uint32 Value) { return Put(Value, 4); }
		FBytes& Zeros(std::size_t Count);
		FBytes& Text(std::string_view Letters);
		/** A text in a field of Size bytes. */
		FBytes& Field(std::string_view Letters, std::size_t Size) { return Text(Letters).Zeros(Size - Letters.size()); }
		FBytes& Add(const FBytes& Other);

	private:
		FBytes& Put(uint32 Value, int32 Size);
	};

	/** A zlib stream that holds the bytes as they are. */
	FBytes Stored(std::span<const uint8> Bytes);
}
