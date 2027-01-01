#pragma once

#include "Jazz1/Play/PlayState.h"
#include "Support/XorShift32.h"

#include <array>
#include <vector>

namespace Carrotus::Tests
{
	/** Keys as somebody would hold them who runs about in a bonus stage: one entry a step. */
	inline std::vector<uint16> BonusKeys(uint32 Seed, std::size_t Steps)
	{
		namespace K = Jazz1::PlayKey;
		constexpr std::array<uint16, 5> Ways{K::Up, K::Up, K::Up, 0, K::Down};
		constexpr std::array<uint16, 4> Turns{0, 0, K::Left, K::Right};
		constexpr std::array<std::size_t, 5> Lengths{4, 9, 18, 30, 45};

		FXorShift32 Dice(Seed);
		std::vector<uint16> Keys;
		uint16 Way = K::Up;
		while (Keys.size() < Steps)
		{
			if (Dice.Below(100) < 15)
			{
				Way = Ways[Dice.Below(5)];
			}
			uint32 Held = Way | uint32{Turns[Dice.Below(4)]};
			if (Dice.Below(100) < 25)
			{
				Held |= K::Jump;
			}
			if (Dice.Below(100) < 15)
			{
				Held |= K::Fire;
			}
			Keys.insert(Keys.end(), Lengths[Dice.Below(5)], static_cast<uint16>(Held));
		}
		Keys.resize(Steps);
		return Keys;
	}
}
