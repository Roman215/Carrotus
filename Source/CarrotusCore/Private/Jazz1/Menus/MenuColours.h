#pragma once

#include "Jazz1/Menus/Menus.h"

namespace Carrotus::Jazz1
{
	/** The main menu as it is dressed today. */
	const FMainMenuPictures& MainMenuPictures(const FMenus& Menus);
	/** Brings back the main menu's colours and pages, and an empty screen, unless its colours still are the ones seen. */
	void SetMainMenuColours(FMenus& Menus);
	/** Another picture's colours with the main menu's for the numbers all of them share. */
	FColourSet WithMenuColours(FColourSet Colours, const FColourSet& MenuColours);
	uint8 BrightnessOf(const FColour& Colour);
}
