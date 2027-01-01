#include "Jazz1/Menus/MenuColours.h"

#include "Jazz1/Menus/MenuDrawing.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	const FMainMenuPictures& MainMenuPictures(const FMenus& Menus)
	{
		return Menus.Screen.HasSnow() ? Menus.Art.Pictures.Christmas : Menus.Art.Pictures.Usual;
	}

	void SetMainMenuColours(FMenus& Menus)
	{
		if (Menus.bAreColoursSet)
		{
			return;
		}
		const FMainMenuPictures& Pictures = MainMenuPictures(Menus);
		FMenuScreen& Screen = Menus.Screen;
		Screen.Shown.Clear();
		Screen.Plain.ShowPicture(Pictures.Plain);
		Screen.Lit.ShowPicture(Pictures.Lit);
		Screen.SetColours(Pictures.Colours);
		Menus.Tint = MakeTint(Pictures.Colours);
		Screen.BeginBackground();
		Menus.bAreColoursSet = true;
	}

	FColourSet WithMenuColours(FColourSet Colours, const FColourSet& MenuColours)
	{
		constexpr std::ptrdiff_t SharedCount = 16;
		std::copy_n(MenuColours.begin(), SharedCount, Colours.begin());
		std::copy_n(MenuColours.end() - SharedCount, SharedCount, Colours.end() - SharedCount);
		return Colours;
	}

	uint8 BrightnessOf(const FColour& Colour)
	{
		return static_cast<uint8>((Colour[0] * 30 + Colour[1] * 59 + Colour[2] * 11) / 100);
	}
}
