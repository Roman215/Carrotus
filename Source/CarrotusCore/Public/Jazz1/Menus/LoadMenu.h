#pragma once

#include "Jazz1/Menus/Menus.h"
#include "Library/Editions.h"

#include <optional>
#include <vector>

namespace Carrotus::Jazz1
{
	struct FSavedChoice
	{
		int32 Slot = 0;
		/** The game is one of those that were saved in another edition, which is to be asked for it. */
		std::optional<EEdition> Elsewhere;
	};

	/**
	 * Asks over the main menu for one of the saved games; nothing where the player goes back. The menu has to be shown again.
	 * Others are the editions with saved games of their own, to which a line leads.
	 */
	CARROTUSCORE_API TScript<std::optional<FSavedChoice>> ChooseSavedGame(FMenus& Menus, std::vector<EEdition> Others = {});
}
