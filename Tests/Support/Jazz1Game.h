#pragma once

#include "Jazz1/Play/Play.h"
#include "Support/PlayerGames.h"

namespace Carrotus::Tests
{
	/** The player's copy of an edition of the first game: its files and what its program knows. */
	struct FJazz1Game
	{
		FGameFolder Folder;
		Jazz1::FProgramTables Tables;
	};

	/** The copy, which has to be there: CARROTUS_REQUIRE_EDITION asks first. */
	FJazz1Game OpenJazz1(EEdition Edition);
}
