#include "Jazz1/Menus/MenuChoice.h"
#include "Jazz1/Menus/MenuColours.h"

#include <array>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 LastItem = static_cast<int32>(EMainMenuItem::Exit);
		/** Where each item lies in the menu's pictures. */
		constexpr std::array<FMenuBox, LastItem + 1> ItemBoxes{{
			{92, 35, 227, 56},
			{90, 58, 231, 79},
			{88, 83, 231, 104},
			{84, 109, 235, 131},
			{82, 137, 237, 162},
			{78, 166, 243, 194},
		}};

		const FMenuBox& BoxOf(int32 Item) { return ItemBoxes[static_cast<std::size_t>(Item)]; }
	}

	bool IsChristmas(int32 Month, int32 Day)
	{
		return Month >= 11 || (Month == 1 && Day < 15);
	}

	TScript<> ShowMainMenu(FMenus& Menus)
	{
		FMenuScreen& Screen = Menus.Screen;
		Screen.bIsMainMenu = true;
		if (!Menus.bIsMenuDrawn)
		{
			SetMainMenuColours(Menus);
			Screen.Work = Screen.Plain;
			co_await Screen.MoveBackground(Screen.Work);
			Screen.Work.Copy(Screen.Lit, BoxOf(Menus.Item));
			co_await Screen.MoveBackground(Screen.Work);
			Screen.Shown = Screen.Work;
			Menus.bIsMenuDrawn = true;
			Menus.DrawnItem = Menus.Item;
		}
		else if (Menus.DrawnItem != Menus.Item)
		{
			for (FMenuPage* const Page : {&Screen.Shown, &Screen.Work})
			{
				Page->Copy(Screen.Plain, BoxOf(Menus.DrawnItem));
				Page->Copy(Screen.Lit, BoxOf(Menus.Item));
			}
			Menus.DrawnItem = Menus.Item;
		}
	}

	TScript<EMenuAnswer> RunMainMenu(FMenus& Menus)
	{
		constexpr int32 MostPictures = 700;
		const EMenuAnswer Answer = co_await RunChoice(Menus, Menus.Item, LastItem, MostPictures, ShowMainMenu);
		co_await ShowMainMenu(Menus);
		co_return Answer;
	}
}
