#pragma once

#include "Jazz1/Mods/HeroLook.h"
#include "Jazz1/Picture/PlayImages.h"

namespace Carrotus::Jazz1
{
	/** Where the pictures lie of a character of the player's own who plays in Jazz's stead. */
	struct FHeroImages
	{
		const FHeroLook* Look = nullptr;
		/** In place of the sprites he is made of; there is no image where it has none of its own. */
		std::array<FSpriteImage, SpriteCount> Sprites{};
		int32 OnPanel = FFrameItem::None;
		/** The level's pictures, with its face where they have his, for who sees through its eyes. */
		FLevelImages InLevel;
	};

	/** Puts them on a level's sheet, which has the level's own already. Colours are the level's. */
	FHeroImages AddHero(const FPlayWorld& World, const FHeroLook& Look, const FColourSet& Colours, FPlayImages& Images);
}
