#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus::Jazz2
{
	/**
	 * The original's luck. It is dealt anew before every step, from a table and the step's number alone; what a draw gives
	 * depends besides only on how many were drawn before it in the same step.
	 */
	struct FRandomNumbers
	{
		using FTable = std::array<uint8, 256>;

		/** Draws take four bytes from any place, so that the last ones reach beyond the 256 a place can name. */
		std::array<uint8, 260> Bytes{};
		uint8 Place = 0;

		CARROTUSCORE_API void Deal(const FTable& Table, uint32 Step);
		CARROTUSCORE_API uint32 Next();
	};

	/** The dice of the C library the original was built with, for the few things it throws them for. */
	inline int32 ThrowLibraryDice(uint32& Dice)
	{
		Dice = Dice * 214013 + 2531011;
		return static_cast<int32>(Dice >> 16 & 0x7fff);
	}
}
