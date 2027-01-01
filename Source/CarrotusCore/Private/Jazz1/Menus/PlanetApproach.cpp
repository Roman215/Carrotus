#include "Jazz1/Menus/FlyingPictures.h"
#include "Jazz1/Menus/FlyingStars.h"
#include "Jazz1/Menus/PlanetScreen.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Sky = 0xff;

		void DrawPlanet(FMenuPage& Page, const FFlyingPicture& Planet, int32 Size)
		{
			DrawFlying(Page, Planet, {.Width = Size, .Height = Size * Planet.Height / Planet.Width}, false);
		}

		/** Size is in 64ths. What the line covered one step before is sky again. */
		void DrawLine(FMenuPage& Page, const FFlyingPicture& Line, int32 Size, int32 MiddleY)
		{
			constexpr int32 FullSize = 0x40;
			const int32 Width = Line.Width * Size / FullSize;
			const int32 Height = Line.Height * Size / FullSize;
			if (Width < 2 || Height < 2)
			{
				return;
			}
			const int32 Left = FMenuPage::Width / 2 - Width / 2;
			const int32 Top = MiddleY - Height / 2;
			Page.Fill({Left, Top, Left + Width / 2 * 2 + 1, Top}, Sky);
			DrawFlying(Page, Line, {.MiddleY = MiddleY + 1, .Width = Width, .Height = Height}, false);
			Page.Fill({Left, Top + Height + 1, Left + Width / 2 * 2 - 1, Top + Height + 1}, Sky);
		}
	}

	TScript<> ApproachPlanet(FMenus& Menus, const FPlanet& Planet)
	{
		constexpr int32 FirstStep = -140;
		constexpr int32 FirstTextStep = -19;
		constexpr int32 LastFlightStep = 350;
		constexpr int32 FirstSize = 2;
		constexpr int32 SizeWithSound = 8;
		constexpr int32 FlightSize = 0x40;
		constexpr int32 LargestSize = 200;
		constexpr int32 LowestNameRow = 0xbb;
		constexpr int32 HintRow = 0x4b;
		constexpr uint8 White = 0x3f;

		FMenuScreen& Screen = Menus.Screen;
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
		const FFlyingPicture Name = MakeTravelLine(Menus.Art.TravelFont, Planet.Name);
		const FFlyingPicture Hint = MakeTravelLine(Menus.Art.TravelFont, Menus.Art.Words.Approaching);
		const FFlyingPicture Globe{FPlanet::Width, FPlanet::SeenHeight, Planet.Pixels};
		FFlyingStars Stars(Screen.Dice);
		FColourSet Colours = Planet.Colours;
		Colours[Sky] = {0, 0, 0};
		Screen.SetColours(Colours);
		FMenuPage& Page = Screen.Shown;
		const FMenuBox Everything{-Page.Margin(), 0, FMenuPage::Width + Page.Margin() - 1, FMenuPage::Height - 1};
		Page.Fill(Everything, Sky);
		Menus.Keys.Forget();

		int32 TextSize = FirstSize;
		int32 NameRow = 0x78;
		int32 Size = FirstSize;
		for (int32 Step = FirstStep; Step <= LastFlightStep && !Menus.Keys.IsWaiting(MenuKey::Escape); ++Step)
		{
			co_await Screen.NextCount();
			Stars.Grow();
			Stars.Step(Page);
			if (Step < FirstTextStep)
			{
				continue;
			}
			TextSize = std::min(TextSize + 1, FlightSize);
			NameRow = std::min(NameRow + 1, LowestNameRow);
			DrawLine(Page, Name, TextSize, NameRow);
			DrawLine(Page, Hint, TextSize, HintRow - TextSize);
			if (Step > 0)
			{
				if (Size == SizeWithSound)
				{
					Menus.Host.StartLevelSound(TravelSound::Planet);
				}
				Size = std::min(Size + 1, FlightSize);
				DrawPlanet(Page, Globe, Size);
			}
		}
		for (int32 Growth = 2; !Menus.Keys.IsWaiting(MenuKey::Escape) && Size <= LargestSize; Growth += 2)
		{
			co_await Screen.NextCount();
			// It begins anew with every step, so that the whole of it is heard only after the last one.
			Menus.Host.StartLevelSound(TravelSound::Landing);
			Size += Growth;
			if (Size <= LargestSize)
			{
				DrawPlanet(Page, Globe, Size);
			}
		}
		co_await Screen.Retrace();
		FColourSet AllWhite;
		AllWhite.fill({White, White, White});
		Screen.SetColours(AllWhite);
		Page.Clear();
		Menus.Keys.Forget();
	}
}
