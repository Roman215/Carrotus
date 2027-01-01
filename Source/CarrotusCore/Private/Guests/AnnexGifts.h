#pragma once

#include "Jazz1/Play/PlayContext.h"
#include "Jazz2/Play/PlayerState.h"

namespace Carrotus::Guests
{
	/** Gives a player who sets out for the annex what the first game has given them, as far as the things there go by it: health, lives and weapons. */
	void Equip(Jazz2::FPlayer& Visitor, const Jazz1::FPlayer& Now);

	/** What they have more or less when they come back is made the first game's: hearts, points, ammunition, shields, boards and all that is there to take. */
	void GiveWhatWasTaken(Jazz1::FPlayContext& C, const Jazz2::FPlayer& Before, Jazz2::FPlayer& Is);
}
