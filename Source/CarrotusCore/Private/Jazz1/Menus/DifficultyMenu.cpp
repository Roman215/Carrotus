#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/MenuColours.h"
#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Menus/PictureMorph.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr FMenuBox OriginalWindow{0x50, 0x3c, 0xf2, 0xb4};
		constexpr int32 LastDifficulty = static_cast<int32>(EDifficulty::Turbo);
		constexpr int32 FadeOutSteps = 15;
		constexpr int32 FadeInSteps = 31;

		void DrawItem(FMenus& Menus, FMenuPage& Page, const FMenuBox& Window, int32 Item, uint8 Ink)
		{
			constexpr int32 RowHeight = 14;
			DrawText(Page, Menus.Art.Font, Menus.Art.Words.Difficulties[static_cast<std::size_t>(Item)], Window.Left + 0x14,
				Window.Top + 0x2d + Item * RowHeight, Ink);
		}

		void DrawRabbit(FMenuPage& Page, int32 RabbitX, int32 RabbitY, FRabbit Rabbit)
		{
			for (int32 Y = 0; Y < FPictureMorph::ShownHeight; ++Y)
			{
				for (int32 X = 0; X < FPictureMorph::ShownWidth; ++X)
				{
					if (const uint8 Number = Rabbit.At(X, Y); Number != 0)
					{
						Page.Set(RabbitX + X, RabbitY + Y, Number);
					}
				}
			}
		}
	}

	TScript<std::optional<EDifficulty>> ChooseDifficulty(FMenus& Menus, const FDifficultyPictures& Pictures)
	{
		constexpr int32 OriginalBeside = 32;
		const auto RabbitOf = [&Pictures](int32 Difficulty) { return FRabbit{Pictures.Page, Difficulty}; };
		const FMenuBox Window{OriginalWindow.Left - Pictures.Wider, OriginalWindow.Top, OriginalWindow.Right + Pictures.Wider, OriginalWindow.Bottom};
		const int32 RabbitX = Window.Right - 0x72;
		const int32 RabbitY = Window.Top + 0x0a;
		FMenuScreen& Screen = Menus.Screen;
		FMenuKeys& Keys = Menus.Keys;
		const FColourSet& MenuColours = MainMenuPictures(Menus).Colours;
		Screen.bIsMainMenu = false;
		FPictureMorph Morph(Screen.Dice, OriginalBeside + 2 * Pictures.Wider);
		co_await Screen.FadeOut(FadeOutSteps);

		Screen.Shown.Clear();
		Screen.Work.Clear();
		DrawPlainWindow(Screen.Work, Window);
		DrawText(Screen.Work, Menus.Art.Font, Menus.Art.Words.DifficultyTitle, Window.Left + 8, Window.Top, MenuInk::Plain, ELetters::Mixed);
		DrawFrame(Screen.Work, Window.Left + 0x10, Window.Top + 0x2a, 0x3c, 0x3b, MenuInk::Dark, MenuInk::Light);
		for (int32 Item = 0; Item <= LastDifficulty; ++Item)
		{
			DrawItem(Menus, Screen.Work, Window, Item, MenuInk::Plain);
		}
		co_await Screen.ShowWork();
		const FMenuPage Empty = Screen.Work;

		int32 Choice = static_cast<int32>(EDifficulty::Medium);
		DrawItem(Menus, Screen.Work, Window, Choice, MenuInk::Lit);
		DrawItem(Menus, Screen.Shown, Window, Choice, MenuInk::Lit);
		DrawRabbit(Screen.Shown, RabbitX, RabbitY, RabbitOf(Choice));
		Screen.TakeOffSnow();
		const FColourSet Colours = WithMenuColours(Pictures.Colours, MenuColours);
		co_await Screen.FadeIn(FadeInSteps, Colours);

		std::optional<bool> Decided;
		while (!Decided)
		{
			co_await Screen.MoveBackground(Screen.Shown);
			int32 Move = 0;
			if (Keys.Take(MenuKey::Down | MenuKey::Right))
			{
				Move = 1;
			}
			else if (Keys.Take(MenuKey::Up | MenuKey::Left))
			{
				Move = -1;
			}
			else if (Keys.Take(MenuKey::Escape))
			{
				Decided = false;
			}
			else if (Keys.Take(MenuKey::Space | MenuKey::Enter))
			{
				Decided = true;
			}
			if (Move != 0)
			{
				Menus.Host.StartSound(EMenuSound::Move);
				const int32 Last = Choice;
				Choice = (Choice + Move + LastDifficulty + 1) % (LastDifficulty + 1);
				Screen.Work = Empty;
				DrawItem(Menus, Screen.Work, Window, Choice, MenuInk::Lit);
				co_await Morph.Turn(Screen, RabbitX, RabbitY, RabbitOf(Last), RabbitOf(Choice));
				Screen.TakeOffSnow();
			}
		}
		Menus.Host.StartSound(EMenuSound::Choose);
		if (*Decided)
		{
			co_await Morph.Shrink(Screen, RabbitX, RabbitY, RabbitOf(Choice));
		}
		else
		{
			co_await Morph.FallApart(Screen, RabbitX, RabbitY, RabbitOf(Choice));
			Screen.Shown.Clear();
			Screen.SetColours(MenuColours);
		}
		co_await Screen.FadeOut(FadeOutSteps);
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
		co_return *Decided ? std::optional(static_cast<EDifficulty>(Choice)) : std::nullopt;
	}
}
