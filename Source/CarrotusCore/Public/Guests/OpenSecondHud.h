#pragma once

#include "Foundation/Result.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Picture/PlayHud.h"

#include <memory>
#include <string_view>

namespace Carrotus
{
	/**
	 * The way the second game shows what a player has, for the first. The first game's own Jazz stands there with his own face where there is a copy of that. It greets in the
	 * language the second game is played in, with a line that Seed has a say in. One of the player's own characters has a hero's place.
	 */
	CARROTUSCORE_API TResult<std::unique_ptr<Jazz1::IPlayHud>> OpenSecondHud(Guests::FGuestGames& Games, std::string_view Language, uint32 Seed, const Mods::FCharacter* Own = nullptr);
}
