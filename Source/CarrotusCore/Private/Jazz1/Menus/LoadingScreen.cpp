#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Menus/PlanetScreen.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Black = 1;
		constexpr int32 LineHeight = 22;

		void DrawLine(FMenus& Menus, std::string_view Text, int32 Y)
		{
			FMenuPage& Page = Menus.Screen.Shown;
			const int32 Width = TextWidth(Menus.Art.Font, Text, ELetters::Mixed);
			DrawText(Page, Menus.Art.Font, Text, FMenuPage::Width / 2 - Width / 2, Y, MenuInk::Plain, ELetters::Mixed);
		}

		std::string InSmallLetters(std::string_view Text)
		{
			std::string Small(Text);
			std::ranges::transform(Small, Small.begin(), [](char Letter) { return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter + ('a' - 'A')) : Letter; });
			return Small;
		}

		std::string NextLevelText(const FMenuWords& Words, std::string_view PlanetName, int32 World, int32 Level)
		{
			constexpr int32 WorldOfTwoLevels = 50;
			constexpr int32 SecondWorld = 51;
			constexpr int32 ThirdWorld = 52;

			const std::string Name = InSmallLetters(PlanetName);
			// An edition without these levels has no words for them.
			const bool bHasNamedLevels = !Words.LevelOne.empty();
			if (bHasNamedLevels && World == WorldOfTwoLevels)
			{
				return Level == 0 ? Words.Loading + Name + Words.LevelOne : Words.SecretLevel;
			}
			if (bHasNamedLevels && (World == SecondWorld || World == ThirdWorld))
			{
				return Words.Loading + Name + (World == SecondWorld ? Words.LevelTwo : Words.LevelThree);
			}
			if (std::string_view(Name).substr(0, Words.BossPlanet.size()) == Words.BossPlanet)
			{
				return Words.Loading + Words.BossLevel;
			}
			const auto Number = static_cast<std::size_t>(Level);
			return Words.Loading + Name + Words.Level + (Number < Words.Numbers.size() ? Words.Numbers[Number] : "");
		}

		/** With a second line the first stands higher. */
		TScript<> ShowLines(FMenus& Menus, std::string First, std::string Second)
		{
			constexpr int32 Row = 87;
			constexpr int32 RowOfTwo = 72;
			constexpr std::size_t FirstGrey = 0xf0;
			constexpr std::array<uint8, 8> Greys{0x04, 0x0c, 0x15, 0x1d, 0x26, 0x2e, 0x37, 0x3f};

			FMenuScreen& Screen = Menus.Screen;
			Menus.bIsMenuDrawn = false;
			Menus.bAreColoursSet = false;
			const bool bHasTwo = !Second.empty();
			for (int32 Wait = bHasTwo ? 1 : 2; Wait > 0; --Wait)
			{
				co_await Screen.Retrace();
				Screen.SetColours({});
				Screen.Shown.Clear();
			}
			FColourSet Colours{};
			for (std::size_t Index = 0; Index < Greys.size(); ++Index)
			{
				Colours[FirstGrey + Index] = {Greys[Index], Greys[Index], Greys[Index]};
			}
			Screen.SetColours(Colours);
			FMenuPage& Page = Screen.Shown;
			Page.Fill({-Page.Margin(), bHasTwo ? 68 : 83, FMenuPage::Width + Page.Margin() - 1, bHasTwo ? 119 : 110}, Black);
			DrawLine(Menus, First, bHasTwo ? RowOfTwo : Row);
			if (bHasTwo)
			{
				DrawLine(Menus, Second, RowOfTwo + LineHeight);
			}
		}
	}

	std::string LoadingText(const FMenuWords& Words, std::string_view PlanetName, const FComingLevel& Coming)
	{
		constexpr int32 StagesInTurn = 3;
		constexpr std::size_t MostLetters = 30;

		std::string Text;
		switch (Coming.Kind)
		{
		case FComingLevel::EKind::Next:
			Text = NextLevelText(Words, PlanetName, Coming.World, Coming.Level);
			break;
		case FComingLevel::EKind::Secret:
			Text = Words.Loading + Words.SecretLevel;
			break;
		case FComingLevel::EKind::Bonus:
			Text = Words.Loading + Words.BonusLevel + Words.Numbers[static_cast<std::size_t>(Coming.BonusStage % StagesInTurn)];
			break;
		case FComingLevel::EKind::AfterSkipped:
			Text = Words.SkippingLevel;
			break;
		}
		return Text.substr(0, MostLetters);
	}

	std::string LevelTitle(const FMenuWords& Words, std::string_view PlanetName, const FComingLevel& Coming)
	{
		std::string Title = LoadingText(Words, PlanetName, Coming);
		for (const std::string& Before : {Words.Loading, InSmallLetters(PlanetName), std::string(" ")})
		{
			Title.erase(0, Title.starts_with(Before) ? Before.size() : 0);
		}
		return Title;
	}

	TScript<> ShowLoading(FMenus& Menus, std::string_view PlanetName, const FComingLevel& Coming)
	{
		const bool bIsBonus = Coming.Kind == FComingLevel::EKind::Bonus;
		return ShowLines(Menus, LoadingText(Menus.Art.Words, PlanetName, Coming), bIsBonus ? Menus.Art.Words.CollectAllGems : std::string());
	}

	TScript<> ShowLoadingOf(FMenus& Menus, std::string_view LevelName)
	{
		return ShowLines(Menus, Shortened(Menus.Art.Font, Menus.Art.Words.Loading + InSmallLetters(LevelName)), {});
	}
}
