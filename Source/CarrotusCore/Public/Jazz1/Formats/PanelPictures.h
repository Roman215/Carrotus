#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The pictures of the panel below the play: the panel itself with its digits under it, and one of each weapon. */
	struct FPanelPictures
	{
		static constexpr int32 Width = 320;
		static constexpr int32 Height = 55;
		static constexpr int32 WeaponCount = 14;
		static constexpr int32 WeaponWidth = 64;
		static constexpr int32 WeaponHeight = 26;

		std::vector<uint8> Panel;
		/** Weapon after weapon, each row by row. */
		std::vector<uint8> Weapons;
	};

	/** Reads PANEL.000. */
	CARROTUSCORE_API TResult<FPanelPictures> ReadPanelPictures(std::span<const uint8> Bytes);
}
