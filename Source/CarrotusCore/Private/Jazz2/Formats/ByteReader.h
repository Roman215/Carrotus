#pragma once

#include "Foundation/Types.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** Reads a file's values one after another. Past the end all is 0, and Ok tells it at last instead of every step. */
	class FByteReader
	{
	public:
		explicit FByteReader(std::span<const uint8> InBytes, std::size_t Start = 0) : Bytes(InBytes), Next(Start) {}

		bool Ok() const { return !bFailed; }
		std::size_t Where() const { return Next; }
		std::span<const uint8> Rest() const { return Bytes.subspan(bFailed ? Bytes.size() : Next); }

		uint8 U8();
		uint16 U16();
		uint32 U32();
		int16 S16() { return static_cast<int16>(U16()); }
		int32 S32() { return static_cast<int32>(U32()); }
		std::span<const uint8> Take(std::size_t Count);
		void Skip(std::size_t Count) { Take(Count); }
		/** A text in a field of Size bytes, which a zero ends sooner. */
		std::string Text(std::size_t Size);
		/** Takes PackedSize bytes of a zlib stream and unpacks them to Size. */
		std::vector<uint8> Unpack(std::size_t PackedSize, std::size_t Size);

	private:
		std::span<const uint8> Bytes;
		std::size_t Next = 0;
		bool bFailed = false;
	};
}
