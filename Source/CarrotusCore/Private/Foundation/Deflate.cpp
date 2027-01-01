#include "Foundation/Deflate.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace Carrotus
{
	namespace
	{
		constexpr std::size_t FarthestBack = 32768;
		constexpr std::size_t ShortestCopy = 3;
		constexpr std::size_t LongestCopy = 258;
		constexpr std::size_t HashCount = 1 << 15;
		/** So many places that begin alike are tried for the longest copy. */
		constexpr int32 MostTries = 48;
		constexpr std::size_t Nowhere = ~std::size_t{0};

		/** Lengths and distances are told as the number of a range, its first value known to both sides, and the place in it. */
		struct FRange
		{
			uint16 First = 0;
			uint8 Bits = 0;
		};

		constexpr std::array<FRange, 29> Lengths{{{3, 0}, {4, 0}, {5, 0}, {6, 0}, {7, 0}, {8, 0}, {9, 0}, {10, 0}, {11, 1}, {13, 1}, {15, 1}, {17, 1},
			{19, 2}, {23, 2}, {27, 2}, {31, 2}, {35, 3}, {43, 3}, {51, 3}, {59, 3}, {67, 4}, {83, 4}, {99, 4}, {115, 4}, {131, 5}, {163, 5},
			{195, 5}, {227, 5}, {258, 0}}};
		constexpr std::array<FRange, 30> Distances{{{1, 0}, {2, 0}, {3, 0}, {4, 0}, {5, 1}, {7, 1}, {9, 2}, {13, 2}, {17, 3}, {25, 3}, {33, 4},
			{49, 4}, {65, 5}, {97, 5}, {129, 6}, {193, 6}, {257, 7}, {385, 7}, {513, 8}, {769, 8}, {1025, 9}, {1537, 9}, {2049, 10}, {3073, 10},
			{4097, 11}, {6145, 11}, {8193, 12}, {12289, 12}, {16385, 13}, {24577, 13}}};

		/** Bits into bytes, the lowest of each byte first. */
		class FBitWriter
		{
		public:
			explicit FBitWriter(std::vector<uint8>& InOut) : Out(InOut) {}

			void Put(uint32 Value, int32 Count)
			{
				Waiting |= uint64{Value} << WaitingCount;
				WaitingCount += Count;
				for (; WaitingCount >= 8; WaitingCount -= 8, Waiting >>= 8)
				{
					Out.push_back(static_cast<uint8>(Waiting));
				}
			}

			/** Codes stand the other way round, their highest bit first. */
			void PutCode(uint32 Code, int32 Count)
			{
				uint32 Turned = 0;
				for (int32 Bit = 0; Bit < Count; ++Bit)
				{
					Turned |= (Code >> Bit & 1) << (Count - 1 - Bit);
				}
				Put(Turned, Count);
			}

			void End() { Put(0, 7); }

		private:
			std::vector<uint8>& Out;
			uint64 Waiting = 0;
			int32 WaitingCount = 0;
		};

		/** A letter, the block's end or a length, in the codes both sides know without being told. */
		void PutSymbol(FBitWriter& Out, uint32 Symbol)
		{
			if (Symbol < 144)
			{
				Out.PutCode(0x30 + Symbol, 8);
			}
			else if (Symbol < 256)
			{
				Out.PutCode(0x190 + Symbol - 144, 9);
			}
			else if (Symbol < 280)
			{
				Out.PutCode(Symbol - 256, 7);
			}
			else
			{
				Out.PutCode(0xc0 + Symbol - 280, 8);
			}
		}

		template <std::size_t Size>
		std::size_t RangeOf(const std::array<FRange, Size>& Ranges, std::size_t Value)
		{
			const auto After = std::ranges::upper_bound(Ranges, Value, {}, &FRange::First);
			return static_cast<std::size_t>(After - Ranges.begin()) - 1;
		}

		void PutCopy(FBitWriter& Out, std::size_t Length, std::size_t Back)
		{
			constexpr uint32 FirstLength = 257;
			const std::size_t OfLength = RangeOf(Lengths, Length);
			PutSymbol(Out, FirstLength + static_cast<uint32>(OfLength));
			Out.Put(static_cast<uint32>(Length - Lengths[OfLength].First), Lengths[OfLength].Bits);
			const std::size_t OfBack = RangeOf(Distances, Back);
			Out.PutCode(static_cast<uint32>(OfBack), 5);
			Out.Put(static_cast<uint32>(Back - Distances[OfBack].First), Distances[OfBack].Bits);
		}

		/** Where the same three bytes stood before, the latest first. */
		class FPlacesBefore
		{
		public:
			explicit FPlacesBefore(std::span<const uint8> InBytes) : Bytes(InBytes), Latest(HashCount, Nowhere), Before(FarthestBack, Nowhere) {}

			void Add(std::size_t At)
			{
				if (At + ShortestCopy <= Bytes.size())
				{
					std::size_t& Place = Latest[HashAt(At)];
					Before[At % FarthestBack] = Place;
					Place = At;
				}
			}

			/** The longest copy for what stands at At: its length, 0 where there is none, and how far back it is. */
			std::size_t Longest(std::size_t At, std::size_t& Back) const
			{
				const std::size_t Most = std::min(LongestCopy, Bytes.size() - At);
				std::size_t Best = ShortestCopy - 1;
				if (Most < ShortestCopy)
				{
					return 0;
				}
				std::size_t Place = Latest[HashAt(At)];
				for (int32 Try = 0; Try < MostTries && Place != Nowhere && At - Place <= FarthestBack && Best < Most; ++Try)
				{
					if (Bytes[Place + Best] == Bytes[At + Best])
					{
						const auto End = std::mismatch(Bytes.begin() + static_cast<std::ptrdiff_t>(At), Bytes.begin() + static_cast<std::ptrdiff_t>(At + Most),
							Bytes.begin() + static_cast<std::ptrdiff_t>(Place));
						const auto Length = static_cast<std::size_t>(End.first - Bytes.begin()) - At;
						if (Length > Best)
						{
							Best = Length;
							Back = At - Place;
						}
					}
					const std::size_t Next = Before[Place % FarthestBack];
					// A place that was written over since is of later bytes.
					Place = Next != Nowhere && Next < Place ? Next : Nowhere;
				}
				return Best >= ShortestCopy ? Best : 0;
			}

		private:
			std::size_t HashAt(std::size_t At) const
			{
				const uint32 Three = Bytes[At] | static_cast<uint32>(Bytes[At + 1]) << 8 | static_cast<uint32>(Bytes[At + 2]) << 16;
				return Three * 0x9e3779b1u >> 17;
			}

			std::span<const uint8> Bytes;
			std::vector<std::size_t> Latest;
			std::vector<std::size_t> Before;
		};

		uint32 Adler32(std::span<const uint8> Bytes)
		{
			constexpr uint32 Prime = 65521;
			uint32 Low = 1;
			uint32 High = 0;
			for (const uint8 Byte : Bytes)
			{
				Low = (Low + Byte) % Prime;
				High = (High + Low) % Prime;
			}
			return High << 16 | Low;
		}
	}

	std::vector<uint8> Deflate(std::span<const uint8> Bytes)
	{
		constexpr uint32 EndOfBlock = 256;
		std::vector<uint8> Packed{0x78, 0x9c};
		FBitWriter Out(Packed);
		// One block, the last, in the codes known to both sides.
		Out.Put(1, 1);
		Out.Put(1, 2);
		FPlacesBefore Places(Bytes);
		for (std::size_t At = 0; At < Bytes.size();)
		{
			std::size_t Back = 0;
			const std::size_t Length = Places.Longest(At, Back);
			if (Length != 0)
			{
				PutCopy(Out, Length, Back);
			}
			else
			{
				PutSymbol(Out, Bytes[At]);
			}
			for (const std::size_t End = At + std::max<std::size_t>(Length, 1); At < End; ++At)
			{
				Places.Add(At);
			}
		}
		PutSymbol(Out, EndOfBlock);
		Out.End();
		const uint32 Sum = Adler32(Bytes);
		for (const int32 Shift : {24, 16, 8, 0})
		{
			Packed.push_back(static_cast<uint8>(Sum >> Shift));
		}
		return Packed;
	}
}
