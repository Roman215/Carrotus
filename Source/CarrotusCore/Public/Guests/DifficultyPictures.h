#pragma once

#include "Foundation/Result.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Formats/MenuPictures.h"
#include "Jazz1/Play/Hero.h"

namespace Carrotus
{
	/** How a hero of the second game looks there at each difficulty, on a page like the first game's Own, whose colours it keeps for all that is around them. That game has no "Turbo": it shares the picture of "Hard". One of the player's own characters may have the hero's place. */
	CARROTUSCORE_API TResult<Jazz1::FDifficultyPictures> ReadDifficultyPictures(
		Guests::FGuestGames& Games, Jazz1::EHero Hero, const Jazz1::FDifficultyPictures& Own, const Mods::FCharacter* Who = nullptr);
}
