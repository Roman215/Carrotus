#pragma once

#include "Foundation/Result.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Formats/Level.h"
#include "Jazz1/Play/Annex.h"

#include <memory>

namespace Carrotus
{
	/** The things of the second game that a level of the first has been lent, with all their pictures and sounds. */
	CARROTUSCORE_API TResult<std::unique_ptr<Jazz1::IAnnex>> OpenAnnex(Guests::FGuestGames& Games, const Jazz1::FLevel& Level);
}
