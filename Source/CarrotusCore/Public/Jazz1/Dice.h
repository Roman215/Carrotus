#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Jazz1
{
	/** The game's own dice. */
	class FDice
	{
	public:
		explicit FDice(uint32 InSeed) : Seed(InSeed) {}

		/** 0 to Limit - 1. */
		uint16 Roll(uint16 Limit)
		{
			Seed = Seed * 0x08088405u + 1;
			return static_cast<uint16>(uint64{Seed} * Limit >> 32);
		}

		uint32 Now() const { return Seed; }

	private:
		uint32 Seed;
	};
}
