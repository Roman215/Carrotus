#pragma once

#include "Jazz1/Menus/Menus.h"

#include <array>
#include <optional>
#include <string>

namespace Carrotus::Jazz1
{
	/** Shows a window with a title and a line or two over the menu until a key is pressed. */
	CARROTUSCORE_API TScript<> ShowMessage(FMenus& Menus, std::string Title, std::string FirstLine, std::string SecondLine = {});
	/** Asks in a window over the menu; nothing where the player gets out of it with Escape. */
	CARROTUSCORE_API TScript<std::optional<bool>> AskYesNo(FMenus& Menus, std::string Question);

	/** Says something over the episodes until a key is pressed. */
	TScript<> ShowOverEpisodes(FMenus& Menus, std::string Title, std::array<std::string, 3> Lines);
	/** Says over the episodes that the player's copy lacks one of them, until a key is pressed. */
	TScript<> ShowNotAvailable(FMenus& Menus);
}
