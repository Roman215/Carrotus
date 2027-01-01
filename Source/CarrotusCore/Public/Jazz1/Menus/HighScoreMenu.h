#pragma once

#include "Jazz1/Menus/Menus.h"

namespace Carrotus::Jazz1
{
	/**
	 * Shows the high scores over the main menu for ten seconds or until a key is pressed. A score that beats the one of its
	 * episode takes its place, and the player writes their name to it. The menu has to be shown again.
	 */
	CARROTUSCORE_API TScript<> ShowHighScores(FMenus& Menus, int32 Episode, int32 Score);
}
