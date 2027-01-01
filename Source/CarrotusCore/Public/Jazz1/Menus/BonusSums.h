#pragma once

#include "Jazz1/Menus/Menus.h"

namespace Carrotus::Jazz1
{
	/** What a player has done in the bonus stages, played one after another. */
	struct FBonusSums
	{
		int32 Stages = 0;
		int32 Gems = 0;
		/** What was left of the time, in all of them together. */
		int32 Seconds = 0;
	};

	/** Shows them until a key is pressed, and leaves the screen black. */
	CARROTUSCORE_API TScript<> ShowBonusSums(FMenus& Menus, const FBonusSums& Sums);
}
