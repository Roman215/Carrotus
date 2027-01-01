#pragma once

#include "ShellParts.h"

namespace Carrotus::Jazz1
{
	/** The port's options over the main menu, until the player goes back to it. */
	TScript<> RunOptions(FShellParts& Shell, bool bInPlay = false);
	/** The player's mods, and the game's content for them to begin with. */
	TScript<> RunModsPage(FShellParts& Shell);
	/** The same in the middle of a level, which stands still and out of sight until then. */
	TScript<> RunOptionsInPlay(FShellParts& Shell);
	/** The keys and buttons of everything the player can do in play. */
	TScript<> RunControlsPage(FShellParts& Shell);
}
