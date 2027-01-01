#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus
{
	/** Unpacks a zlib stream (RFC 1950 and 1951) piece by piece. Nearly every file of the second game is packed in them. */
	class FInflater
	{
	public:
		/** The packed bytes have to outlive it. */
		CARROTUSCORE_API explicit FInflater(std::span<const uint8> Packed);

		/** Fills Out with what comes next; false where the stream is damaged or ends too soon, and from then on. */
		CARROTUSCORE_API bool Read(std::span<uint8> Out);

	private:
		static constexpr std::size_t WindowSize = 32768;
		static constexpr int32 LongestCode = 15;
		static constexpr int32 QuickBits = 10;

		/** Codes of 1 to 15 bits: short ones are found by their bits at once, longer ones length by length. */
		struct FCodes
		{
			/** The symbol and, above it, the code's length, by the next bits; 0 where the code is longer. */
			std::array<uint16, 1 << QuickBits> Quick{};
			std::array<uint16, LongestCode + 1> Counts{};
			std::array<uint16, 288> Symbols{};

			/** False for lengths no codes can have. */
			bool Make(std::span<const uint8> Lengths);
		};

		/** The packed bytes bit by bit, the lowest of each byte first. */
		struct FBits
		{
			std::span<const uint8> Packed;
			std::size_t At = 0;
			uint64 Next = 0;
			int32 Count = 0;
			/** More was asked for than there is, or for a code that means nothing. */
			bool bFailed = false;

			/** From here on 56 at least can be taken one after the other, or all that are left. */
			void Fill();
			/** Up to 16. */
			uint32 Take(int32 Wanted);
			int32 Symbol(const FCodes& Codes);
			/** Goes on to where a byte begins, and gives back those that are not taken yet. */
			void GoToByte();
		};

		enum class EPart : uint8
		{
			Header,
			Stored,
			Codes,
			End,
			Damaged,
		};

		void BeginBlock();
		bool ReadCodes();
		/** These fill Out from its byte Next on, as far as they lead, and return where they have got to. */
		std::size_t ReadLetters(std::span<uint8> Out, std::size_t Next);
		std::size_t ReadStored(std::span<uint8> Out, std::size_t Next);
		std::size_t Copy(std::span<uint8> Out, std::size_t Next);
		/** Reads where to copy from, and how much, for one of the lengths the letters go on with; Written bytes are there. */
		bool ReadCopy(FBits& From, std::size_t Length, std::size_t Written);
		void Remember(std::span<const uint8> Out);

		FBits Bits;
		EPart Part = EPart::Header;
		bool bIsLast = false;
		std::size_t StoredLeft = 0;
		std::size_t CopyLeft = 0;
		std::size_t CopyDistance = 0;
		FCodes Letters;
		FCodes Distances;
		/** The latest bytes of the pieces before this one, of which there were Before in all. */
		std::vector<uint8> Window;
		std::size_t Before = 0;
	};

	/** A whole zlib stream that holds exactly Size bytes. */
	CARROTUSCORE_API TResult<std::vector<uint8>> Inflate(std::span<const uint8> Packed, std::size_t Size);
}
