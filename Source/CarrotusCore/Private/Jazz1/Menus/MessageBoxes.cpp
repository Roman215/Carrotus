#include "Jazz1/Menus/MessageBoxes.h"

#include "Jazz1/Menus/MenuDrawing.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 Middle = FMenuPage::Width / 2;
		/** From a window's side to its text, and what the window is wider than that. */
		constexpr int32 TextX = 0x14;
		constexpr int32 Margins = 2 * TextX;
	}

	TScript<> ShowMessage(FMenus& Menus, std::string Title, std::string FirstLine, std::string SecondLine)
	{
		constexpr int32 Top = 0x28;
		constexpr int32 Bottom = 0x56;
		constexpr int32 BottomOfTwo = 0x66;

		FMenuPage& Work = Menus.Screen.Work;
		const FFont& Font = Menus.Art.Font;
		const FMenuPage Behind = Work;
		// The title's letters are of another width than those it is measured by.
		const int32 Width =
			std::max({TextWidth(Font, Title), TextWidth(Font, FirstLine), TextWidth(Font, SecondLine)}) + Margins;
		const int32 Left = Middle - Width / 2;
		DrawWindow(Work, {Left, Top, Left + Width, SecondLine.empty() ? Bottom : BottomOfTwo}, Menus.Tint);
		DrawText(Work, Font, Title, Left + TextX, Top, MenuInk::Lit, ELetters::Mixed);
		DrawText(Work, Font, FirstLine, Left + TextX, 0x44, MenuInk::Plain);
		DrawText(Work, Font, SecondLine, Left + TextX, 0x50, MenuInk::Plain);
		co_await Menus.Screen.ShowWork();
		co_await Menus.Screen.WaitForKey(Menus.Keys);
		Work = Behind;
		co_await Menus.Screen.ShowWork();
	}

	TScript<std::optional<bool>> AskYesNo(FMenus& Menus, std::string Question)
	{
		constexpr int32 Top = 0x5a;
		constexpr int32 AnswerY = 0x72;
		constexpr int32 BlinksFor = 16;

		FMenuScreen& Screen = Menus.Screen;
		FMenuKeys& Keys = Menus.Keys;
		const FMenuWords& Words = Menus.Art.Words;
		const FFont& Font = Menus.Art.Font;
		const FMenuPage Behind = Screen.Work;
		const int32 Half = std::min(TextWidth(Font, Question, ELetters::Mixed) + Margins, FMenuPage::Width) / 2;
		const int32 YesX = Middle - Half + TextX;
		const int32 NoX = Middle + Half - 0x2a;
		DrawWindow(Screen.Work, {Middle - Half, Top, Middle + Half - 2, 0x88}, Menus.Tint);
		DrawText(Screen.Work, Font, Question, YesX, Top, MenuInk::Plain, ELetters::Mixed);
		DrawText(Screen.Work, Font, Words.Yes, YesX, AnswerY, MenuInk::Lit);
		DrawText(Screen.Work, Font, Words.No, NoX, AnswerY, MenuInk::Lit);
		co_await Screen.ShowWork();

		Keys.Forget();
		std::optional<bool> Answer = true;
		for (int32 Blink = 0;; Blink = (Blink + 1) % BlinksFor)
		{
			const uint8 ChosenInk = Blink < BlinksFor / 2 ? MenuInk::Plain : MenuInk::Lit;
			DrawText(Screen.Shown, Font, Words.Yes, YesX, AnswerY, *Answer ? ChosenInk : MenuInk::Lit);
			DrawText(Screen.Shown, Font, Words.No, NoX, AnswerY, *Answer ? MenuInk::Lit : ChosenInk);
			if (Keys.Take(MenuKey::Left))
			{
				Answer = true;
			}
			else if (Keys.Take(MenuKey::Right))
			{
				Answer = false;
			}
			else if (Keys.IsWaiting(MenuKey::Escape))
			{
				Answer = std::nullopt;
				break;
			}
			else if (Keys.IsWaiting(MenuKey::Y | MenuKey::Z | MenuKey::N))
			{
				Answer = Keys.IsWaiting(MenuKey::Y | MenuKey::Z);
				break;
			}
			else if (Keys.IsWaiting(MenuKey::Enter))
			{
				break;
			}
			co_await Screen.MoveBackground(Screen.Shown);
		}
		Keys.Forget();
		Screen.Work = Behind;
		co_await Screen.ShowWork();
		co_return Answer;
	}

	TScript<> ShowNotAvailable(FMenus& Menus)
	{
		return ShowOverEpisodes(Menus, Menus.Art.Words.NotAvailableTitle, Menus.Art.Words.NotAvailable);
	}

	TScript<> ShowOverEpisodes(FMenus& Menus, std::string Title, std::array<std::string, 3> Lines)
	{
		constexpr int32 Top = 0x46;
		constexpr int32 Bottom = 0x90;
		constexpr uint8 Rim = 0xf0;
		constexpr std::array<int32, 3> LineRows{0x5e, 0x6c, 0x7a};

		FMenuScreen& Screen = Menus.Screen;
		const FFont& Font = Menus.Art.Font;
		const FMenuPage Work = Screen.Work;
		FMenuPage Behind = Screen.Shown;
		Screen.Work = Screen.Shown;

		int32 Width = TextWidth(Font, Title, ELetters::Mixed);
		for (const std::string& Line : Lines)
		{
			Width = std::max(Width, TextWidth(Font, Line, ELetters::Mixed));
		}
		Width = std::min(Width + Margins, FMenuPage::Width);
		const int32 Left = Middle - Width / 2;
		Screen.Work.Fill({Left, Top, Left + Width, Bottom}, MenuInk::Black);
		DrawFrame(Screen.Work, Left + 4, Top + 0x15, Width - 7, 0x32, Rim, MenuInk::Light);
		DrawFrame(Screen.Work, Left, Top - 1, Width + 2, 0x4c, MenuInk::Light, Rim);
		DrawText(Screen.Work, Font, Title, Left + TextX, Top, MenuInk::Lit, ELetters::Mixed);
		for (std::size_t Line = 0; Line < LineRows.size(); ++Line)
		{
			DrawText(Screen.Work, Font, Lines[Line], Left + TextX, LineRows[Line], MenuInk::Plain);
		}
		Screen.Shown = Screen.Work;
		co_await Screen.WaitForKey(Menus.Keys);
		Screen.Work = Work;
		co_await Screen.MoveBackground(Behind);
		co_await Screen.MoveBackground(Behind);
		Screen.Shown = Behind;
	}
}
