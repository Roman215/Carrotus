#pragma once

#include "Foundation/Result.h"
#include "Jazz2/Picture/PlayPanel.h"
#include "Library/GameLibrary.h"

#include <memory>

namespace Carrotus
{
	class FGameFolder;
	namespace Jazz2
	{
		class FAnimationLibrary;
	}

	/** The first game's panel for the second, from the player's copies of both. */
	CARROTUSCORE_API TResult<std::unique_ptr<Jazz2::IPlayPanel>> OpenFirstPanel(const FInstalledEdition& FirstGame, const FGameFolder& SecondGame, const Jazz2::FAnimationLibrary& Animations);
}
