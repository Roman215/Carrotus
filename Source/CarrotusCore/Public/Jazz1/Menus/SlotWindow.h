#pragma once

#include "Jazz1/Menus/PlayWindow.h"

#include <optional>
#include <string>

namespace Carrotus::Jazz1
{
	struct FChosenSlot
	{
		int32 Slot = 0;
		/** What the game that is saved there is to be called, or what the one to load is called. */
		std::string Name;
		/** The player gave none, and this is what the port calls it. */
		bool bNameIsMadeUp = false;
	};

	/** Asks in a window over the game where to save it; nothing where the player goes back. Now is the picture that goes with it, seen while its name is typed. */
	CARROTUSCORE_API TScript<std::optional<FChosenSlot>> ChooseSlotToSave(FMenus& Menus, FPlayWindow& Window, int32 CameraX, std::shared_ptr<const FColouredPicture> Now = nullptr);
	/** The same for a game to load, for which a slot must not be empty. */
	CARROTUSCORE_API TScript<std::optional<FChosenSlot>> ChooseSlotToLoad(FMenus& Menus, FPlayWindow& Window);
}
