#pragma once

#include "Jazz1/Play/PlayerState.h"

#include <array>

namespace Carrotus::Guests
{
	/** What is like none of the second game's weapons: a level's own, the charge, and numbers without a weapon. */
	inline constexpr int32 NoPair = -1;

	/** The second game's weapon that one of the first comes nearest to, or that the first one's number is lent to. */
	constexpr int32 SecondWeaponOf(uint8 Weapon)
	{
		constexpr std::array<int32, Jazz1::WeaponCount> Pairs{0, 5, 4, 1, NoPair, 6, NoPair, NoPair, NoPair, NoPair, NoPair, NoPair, NoPair, NoPair, 2, 3, 7, 8};
		return Pairs[Weapon % Pairs.size()];
	}

	/** The second game counts the flames of one shot of the toaster. */
	constexpr int32 AmmoOfShot(int32 SecondWeapon)
	{
		constexpr int32 Toaster = 5;
		constexpr int32 FlamesOfShot = 32;
		return SecondWeapon == Toaster ? FlamesOfShot : 1;
	}
}
