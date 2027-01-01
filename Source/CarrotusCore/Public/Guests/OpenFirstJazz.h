#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Play/FirstJazz.h"
#include "Library/GameLibrary.h"

namespace Carrotus::Mods
{
	struct FCharacter;
}

namespace Carrotus
{
	/**
	 * Reads the hero of the first game from the player's copy of it, to be played in the second, whose library says where his pictures
	 * and samples have to fit in. His pictures are painted in the numbers from FirstColour on; from 0 they are those he has at home. Who
	 * is one of the player's own characters who plays like him, seen and heard in his stead: their colours are the numbers above his, and play still goes by his pictures.
	 */
	CARROTUSCORE_API TResult<Jazz2::FFirstJazz> OpenFirstJazz(const FInstalledEdition& FirstGame, const Jazz2::FAnimationLibrary& SecondGame,
		std::size_t FirstColour = Jazz2::FFirstJazz::FirstColour, const Mods::FCharacter* Who = nullptr);
}
