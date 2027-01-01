#include "Jazz1/Menus/BonusSums.h"

#include "Jazz1/Menus/MenuColours.h"
#include "Jazz1/Menus/MenuDrawing.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The original writes the last digit without the minutes taken off it. */
		std::string AverageOf(const FBonusSums& Sums)
		{
			const int32 Average = Sums.Stages > 0 ? Sums.Seconds / Sums.Stages : 0;
			return std::to_string(Average / 60) + ':' + std::to_string(Average % 60 / 10) + std::to_string(Average % 10);
		}
	}

	TScript<> ShowBonusSums(FMenus& Menus, const FBonusSums& Sums)
	{
		constexpr FMenuBox Box{0x28, 0x28, 0x118, 0xa0};
		constexpr int32 NameX = 0x48;
		constexpr int32 ValueX = 0xdc;
		constexpr int32 FadeSteps = 15;

		const FMenuWords& Words = Menus.Art.Words;
		const FFont& Font = Menus.Art.Font;
		FMenuScreen& Screen = Menus.Screen;
		FMenuPage& Page = Screen.Work;
		Screen.bIsMainMenu = false;
		Menus.bAreColoursSet = false;
		SetMainMenuColours(Menus);
		Screen.Shown.Clear();
		Page.Clear();
		DrawWindow(Page, Box, Menus.Tint);
		DrawFrame(Page, 0x36, 0x46, 0xd4, 0x3c, MenuInk::Dark, MenuInk::Light);
		DrawText(Page, Font, Words.SumsTitle, 0x3a, Box.Top + 1, MenuInk::Plain, ELetters::Mixed);
		const auto Write = [&](std::string_view Name, std::string_view Value, int32 Y)
		{
			DrawText(Page, Font, Name, NameX, Y, MenuInk::Plain);
			DrawText(Page, Font, Value, ValueX, Y, MenuInk::Plain);
		};
		Write(Words.StagesFinished, std::to_string(Sums.Stages), 0x4a);
		Write(Words.TotalGems, std::to_string(Sums.Gems), 0x5a);
		Write(Words.AverageTime, AverageOf(Sums), 0x6a);
		DrawText(Page, Font, Words.PressAnyKey, 0x38, 0x8c, MenuInk::Lit);
		co_await Screen.ShowWork();
		co_await Screen.WaitForKey(Menus.Keys);
		co_await Screen.FadeOut(FadeSteps);
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
	}
}
