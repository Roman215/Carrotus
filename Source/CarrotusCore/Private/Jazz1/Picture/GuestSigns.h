#pragma once

#include "Jazz1/Mods/HeroLook.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Play/Guest.h"

namespace Carrotus::Jazz1
{
	/**
	 * The pictures of a level with a guest's face where they have Jazz's: on the white signs that checkpoints and a level's end turn
	 * into, on another life, and on the posters that are out for his head. They come on the sheet beside his.
	 */
	FLevelImages ShowGuestOnSigns(const FPlayWorld& World, const IGuest& Guest, FPlayImages& Images);
	/** The same with the pictures a character of the player's own has for them. Where they show his face, they show that of its picture of another life. Colours are the level's. */
	FLevelImages ShowHeroOnSigns(const FPlayWorld& World, const FHeroLook& Hero, const FColourSet& Colours, FPlayImages& Images);
}
