#pragma once

#include "Foundation/Result.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Play/Guest.h"

#include <memory>

namespace Carrotus
{
	/** One of the second game's heroes, to be played in the first game, or the first game's own Jazz, to be played as if he came from there; or one of the player's own characters who plays like that hero. */
	CARROTUSCORE_API TResult<std::unique_ptr<Jazz1::IGuest>> OpenGuest(Guests::FGuestGames& Games, Jazz1::EHero Hero, const Mods::FCharacter* Own = nullptr);
}
