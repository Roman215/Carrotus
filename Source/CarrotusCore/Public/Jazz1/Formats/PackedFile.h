#pragma once

#include "Foundation/Types.h"

#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/**
	 * One of the game's data files, read from front to back. What does not fit the file fails it for good: everything
	 * read from then on is zero, so a reader asks once, at its end.
	 */
	class FPackedFile
	{
	public:
		explicit FPackedFile(std::span<const uint8> InBytes, std::size_t Start = 0) : Bytes(InBytes), Position(Start) {}

		bool HasFailed() const { return bFailed; }
		std::size_t Tell() const { return Position; }

		CARROTUSCORE_API uint8 U8();
		CARROTUSCORE_API uint16 U16();
		int16 S16() { return static_cast<int16>(U16()); }
		CARROTUSCORE_API void Raw(std::span<uint8> Out);
		CARROTUSCORE_API void Skip(std::size_t Count);

		/** A block kept as runs. Some of the files stop where the rest would be of no use: Out keeps what it had there. */
		CARROTUSCORE_API void Packed(std::span<uint8> Out);
		CARROTUSCORE_API void SkipPacked();

		/** A text in a field of fixed size: its length, then its letters. */
		CARROTUSCORE_API std::string Text(std::size_t FieldSize);

	private:
		std::span<const uint8> Bytes;
		std::size_t Position = 0;
		bool bFailed = false;
	};
}
