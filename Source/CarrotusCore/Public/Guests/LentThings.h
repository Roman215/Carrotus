#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Guests
{
	/**
	 * Whether a level of the first game can have this of the second, which is told by that game's word for it. What only its own level has a use for cannot be lent: bosses,
	 * signs of other levels, scenery, water and light.
	 */
	CARROTUSCORE_API bool CanBeLent(uint32 Word);
}
