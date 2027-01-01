#pragma once

#include "Jazz1/Formats/Planet.h"
#include "ShellParts.h"

namespace Carrotus::Jazz1
{
	/** The level the game has come to: one of the game's own, or of the episode the player has made. */
	TResult<FPlayWorld> LoadComingLevel(FShellParts& Shell);
	/** The planet of the world the game is in, with the name that world has; nothing where there is none. */
	std::optional<FPlanet> PlanetOfGame(const FShellParts& Shell);
	/** What a level of the player's says of itself; nothing for a game's own. */
	std::optional<Episodes::FLevelHead> HeadOfComing(const FGameCourse& Game);

	/** The game's place as it is kept in a saved game, and found again. */
	FSavedPlace KeepPlace(const FGameCourse& Game);
	/** False where the episode or the level is not there any more; then nothing changes. */
	bool FindPlace(const FShellParts& Shell, const FSavedGame& Saved, FGameCourse& Game);
}
