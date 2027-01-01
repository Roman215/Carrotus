#include "Jazz1/Menus/HighScoreMenu.h"

#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Menus/MessageBoxes.h"
#include "Jazz1/Menus/NameEntry.h"

#include <optional>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr FMenuBox Window{0x14, 0x0f, 0x12c, 0xbe};
		constexpr int32 NameX = 0x5e;
		constexpr int32 NameEnd = 0xc5;
		constexpr int32 RowHeight = 12;
		constexpr int32 CursorWidth = 9;

		int32 RowOf(int32 Episode) { return 0x3c + Episode * RowHeight; }

		/** Thousands stand apart, and millions are counted with two places behind the point. So is a cheater's word cut in two. */
		std::string ScoreText(const FMenuWords& Words, int32 Score)
		{
			const std::string Digits = Score < 0 ? Words.Cheated : std::to_string(Score);
			if (Digits.size() >= 7)
			{
				const std::size_t Head = Digits.size() - 6;
				return Digits.substr(0, Head) + Words.Point + Digits.substr(Head, 2) + Words.Millions;
			}
			if (Digits.size() > 3)
			{
				const std::size_t Head = Digits.size() - 3;
				return Digits.substr(0, Head) + Words.Point + Digits.substr(Head);
			}
			return Digits;
		}

		void DrawTable(FMenus& Menus, const FHighScores& Scores)
		{
			constexpr int32 LineRow = 0x39;
			constexpr int32 LineLeft = 0x18;
			constexpr int32 LineLength = 270;
			constexpr int32 HeadingRow = 0x25;
			constexpr int32 EpisodeMiddle = 0x36;
			constexpr int32 ScoreEnd = 0x124;

			FMenuPage& Page = Menus.Screen.Work;
			const FFont& Font = Menus.Art.Font;
			const FMenuWords& Words = Menus.Art.Words;
			DrawWindow(Page, Window, Menus.Tint);
			DrawText(Page, Font, Words.ScoresTitle, 0x26, 0x10, MenuInk::Plain, ELetters::Mixed);
			Page.Fill({LineLeft, LineRow, LineLeft + LineLength - 1, LineRow}, MenuInk::Light);
			DrawText(Page, Font, Words.ScoresName, NameX, HeadingRow, MenuInk::Lit, ELetters::Mixed);
			DrawText(Page, Font, Words.ScoresEpisode, 0x1c, HeadingRow, MenuInk::Lit, ELetters::Mixed);
			DrawText(Page, Font, Words.ScoresScore, 0xf5, HeadingRow, MenuInk::Lit, ELetters::Mixed);
			for (const int32 X : {0x5c, 0xc6})
			{
				Page.Fill({X, 0x24, X, 0xba}, MenuInk::Light);
			}
			for (int32 Episode = 0; Episode < static_cast<int32>(FHighScores::Count); ++Episode)
			{
				const std::size_t Index = static_cast<std::size_t>(Episode);
				const std::string_view Key = std::string_view(Words.EpisodeKeys).substr(Index, 1);
				const std::string Score = ScoreText(Words, Scores.Best[Index].Score);
				DrawText(Page, Font, Key, EpisodeMiddle - TextWidth(Font, Key) / 2, RowOf(Episode), MenuInk::Plain);
				DrawText(Page, Font, Scores.Best[Index].Name, NameX, RowOf(Episode), MenuInk::Plain);
				DrawText(Page, Font, Score, ScoreEnd - TextWidth(Font, Score), RowOf(Episode), MenuInk::Plain);
			}
		}

		/** Writes the name in both pages. */
		void DrawName(FMenus& Menus, std::string_view Name, int32 Y, uint8 Ink)
		{
			DrawText(Menus.Screen.Work, Menus.Art.Font, Name, NameX, Y, Ink);
			DrawText(Menus.Screen.Shown, Menus.Art.Font, Name, NameX, Y, Ink);
		}

		void ClearName(FMenus& Menus, int32 Y)
		{
			Menus.Screen.Work.Fill({NameX, Y, NameEnd, Y + CursorWidth}, MenuInk::Black);
			Menus.Screen.Shown.Fill({NameX, Y, NameEnd, Y + CursorWidth}, MenuInk::Black);
		}

		/** Lets the player write their name; nothing where they press Escape. */
		TScript<std::optional<std::string>> TypeName(FMenus& Menus, int32 Y)
		{
			constexpr uint8 TypeSound = 27;
			constexpr int32 CursorShows = 6;
			constexpr int32 CursorPeriod = 11;

			FMenuScreen& Screen = Menus.Screen;
			FMenuKeys& Keys = Menus.Keys;
			std::string Name = Menus.PlayerName;
			Keys.Forget();
			int32 Blink = 0;
			while (true)
			{
				ClearName(Menus, Y);
				DrawName(Menus, Name, Y, MenuInk::Lit);
				const int32 CursorX = NameX + TextWidth(Menus.Art.Font, Name) + 1;
				char Letter = 0;
				bool bIsDone = false;
				bool bGivesUp = false;
				do
				{
					++Blink;
					const uint8 Number = Blink < CursorShows ? MenuInk::Cursor : MenuInk::Black;
					Blink = Blink == CursorPeriod ? 0 : Blink;
					Screen.Work.Fill({CursorX, Y, CursorX + CursorWidth - 1, Y + CursorWidth}, Number);
					Screen.Shown.Fill({CursorX, Y, CursorX + CursorWidth - 1, Y + CursorWidth}, Number);
					co_await Screen.MoveBackground(Screen.Shown);
					co_await Screen.MoveBackground(Screen.Shown);
					co_await Screen.Retrace();
					Letter = Keys.TakeLetter();
					bIsDone = Letter == 0 && Keys.Take(MenuKey::Enter);
					bGivesUp = Letter == 0 && !bIsDone && Keys.Take(MenuKey::Escape);
				} while (Letter == 0 && !bIsDone && !bGivesUp);
				Menus.Host.StartLevelSound(TypeSound);
				if (bIsDone)
				{
					co_return Name;
				}
				if (bGivesUp)
				{
					co_return std::nullopt;
				}
				EditName(Name, Letter, FHighScore::MostLetters);
			}
		}
	}

	TScript<> ShowHighScores(FMenus& Menus, int32 Episode, int32 Score)
	{
		constexpr int32 SecondsShown = 10;
		constexpr int32 SecondsAfterName = 30;
		constexpr uint8 DoneSound = 10;

		FHighScores Scores = Menus.Host.HighScores();
		if (Episode < 0 || Episode >= static_cast<int32>(FHighScores::Count))
		{
			co_return;
		}
		FMenuScreen& Screen = Menus.Screen;
		FHighScore& Best = Scores.Best[static_cast<std::size_t>(Episode)];
		const FMenuPage Behind = Screen.Work;
		if (Score <= Best.Score)
		{
			DrawTable(Menus, Scores);
			co_await Screen.ShowWork();
			co_await Screen.WaitForKey(Menus.Keys, SecondsShown);
			Screen.Work = Behind;
		}
		else
		{
			Best = {Menus.PlayerName, Score};
			const int32 Y = RowOf(Episode);
			DrawTable(Menus, Scores);
			DrawName(Menus, Menus.PlayerName, Y, MenuInk::Lit);
			co_await Screen.ShowWork();
			Menus.Keys.LetterUse = ELetterUse::Text;
			const std::optional<std::string> Name = co_await TypeName(Menus, Y);
			Menus.Keys.LetterUse = ELetterUse::Moves;
			Menus.PlayerName = Name.value_or(Menus.PlayerName);
			Best.Name = Menus.PlayerName;
			Menus.Host.SetHighScores(Scores);
			if (Name)
			{
				if (!Menus.Host.SaveHighScores())
				{
					const FMenuWords& Words = Menus.Art.Words;
					co_await ShowMessage(Menus, Words.ErrorTitle, Words.WriteProtected, Words.ScoresNotWritten);
				}
			}
			Menus.Host.StartLevelSound(DoneSound);
			ClearName(Menus, Y);
			DrawName(Menus, Menus.PlayerName, Y, MenuInk::Plain);
			co_await Screen.WaitForKey(Menus.Keys, SecondsAfterName);
			Screen.Shown = Behind;
		}
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
	}
}
