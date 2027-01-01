#pragma once

#include "Foundation/Types.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** The keys play looks at, as bits. */
	namespace PlayKey
	{
		inline constexpr uint16 Left = 1 << 0;
		inline constexpr uint16 Right = 1 << 1;
		inline constexpr uint16 Up = 1 << 2;
		inline constexpr uint16 Down = 1 << 3;
		inline constexpr uint16 Jump = 1 << 4;
		inline constexpr uint16 Fire = 1 << 5;
		inline constexpr uint16 NextWeapon = 1 << 6;
		/** Choose a weapon by its number; five of them in a row. */
		inline constexpr uint16 FirstWeapon = 1 << 7;
		inline constexpr int32 WeaponKeys = 5;
		/** Means something to guests alone. */
		inline constexpr uint16 Run = 1 << 12;
		/** Choose one of the second game's weapons; as many in a row as there are of them. */
		inline constexpr uint32 FirstLentWeapon = 1 << 13;
	}

	/** What the players hold down during a step. */
	struct FPlayInput
	{
		/** The first one's, and the others' in their order. */
		uint32 Keys = 0;
		/** Play stands still after this step, which says so. */
		bool bPauses = false;
		std::array<uint32, 3> KeysOfOthers{};

		uint32 KeysOf(int32 Player) const { return Player == 0 ? Keys : KeysOfOthers[static_cast<std::size_t>(Player - 1)]; }
	};

	/** What moves the player beside the keys: a stick, or a demo that was recorded with one. Looked at every fourth step. */
	struct FStick
	{
		int16 X = 0;
		int16 Y = 0;
		bool bFire = false;
		bool bJump = false;
		bool bWeapon = false;
	};
}
