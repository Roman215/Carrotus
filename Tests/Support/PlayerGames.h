#pragma once

#include "Library/GameFolder.h"
#include "Library/GameLibrary.h"

#include <catch_amalgamated.hpp>

namespace Carrotus::Tests
{
	/** The games this computer has, found as the port finds them: in the repository's Games folder or where GOG put them. */
	const FGameLibrary& PlayerGames();
}

/** Declares `Name`, the folder of the player's copy of an edition, or skips the test, loudly, where there is none. */
#define CARROTUS_REQUIRE_EDITION(Name, EditionId)                                                          \
	if (::Carrotus::Tests::PlayerGames().Find(EditionId) == nullptr)                                       \
	{                                                                                                      \
		SKIP("the player's copy was not found: " #EditionId);                                              \
	}                                                                                                      \
	const ::Carrotus::FGameFolder Name(::Carrotus::Tests::PlayerGames().Find(EditionId)->Folder())
