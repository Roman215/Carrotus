#pragma once

#include "Foundation/Types.h"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <vector>

namespace Carrotus
{
	/** A yes or no for each of many places. */
	class FBits
	{
	public:
		FBits() = default;
		explicit FBits(std::size_t InSize) : Words((InSize + BitsPerWord - 1) / BitsPerWord) {}

		bool Has(std::size_t Place) const { return (Words[Place / BitsPerWord] >> Place % BitsPerWord & 1) != 0; }
		void Add(std::size_t Place) { Words[Place / BitsPerWord] |= uint64{1} << Place % BitsPerWord; }
		void Remove(std::size_t Place) { Words[Place / BitsPerWord] &= ~(uint64{1} << Place % BitsPerWord); }

		std::size_t Count() const
		{
			std::size_t All = 0;
			for (const uint64 Word : Words)
			{
				All += static_cast<std::size_t>(std::popcount(Word));
			}
			return All;
		}

		FBits& operator|=(const FBits& Other)
		{
			std::ranges::transform(Words, Other.Words, Words.begin(), [](uint64 Mine, uint64 Its) { return Mine | Its; });
			return *this;
		}
		FBits& operator&=(const FBits& Other)
		{
			std::ranges::transform(Words, Other.Words, Words.begin(), [](uint64 Mine, uint64 Its) { return Mine & Its; });
			return *this;
		}
		/** Without those that another has. */
		FBits& operator-=(const FBits& Other)
		{
			std::ranges::transform(Words, Other.Words, Words.begin(), [](uint64 Mine, uint64 Its) { return Mine & ~Its; });
			return *this;
		}
		friend FBits operator|(FBits First, const FBits& Second) { return First |= Second; }
		friend FBits operator&(FBits First, const FBits& Second) { return First &= Second; }
		friend FBits operator-(FBits First, const FBits& Second) { return First -= Second; }

		static FBits All(std::size_t InSize)
		{
			FBits Bits(InSize);
			for (std::size_t Place = 0; Place < InSize; ++Place)
			{
				Bits.Add(Place);
			}
			return Bits;
		}

		/** Also has each place whose next one is there. */
		void SpreadDown()
		{
			for (std::size_t Word = 0; Word < Words.size(); ++Word)
			{
				Words[Word] |= Words[Word] >> 1 | (Word + 1 < Words.size() ? Words[Word + 1] << (BitsPerWord - 1) : 0);
			}
		}

	private:
		static constexpr std::size_t BitsPerWord = 64;

		std::vector<uint64> Words;
	};
}
