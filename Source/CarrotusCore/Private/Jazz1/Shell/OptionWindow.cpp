#include "OptionWindow.h"

#include "Jazz1/Menus/MenuChoice.h"
#include "Jazz1/Menus/MenuDrawing.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** With more than these the page goes along with the choice: closer together they could not be read. */
		constexpr int32 MostSeen = 13;

		/** What a line has, and less where so many of them would not fit on the screen. */
		int32 RowHeightFor(int32 LineCount)
		{
			constexpr int32 Usual = 14;
			constexpr int32 MostRows = 160;
			return std::min(Usual, MostRows / LineCount);
		}

		void DrawOption(FMenus& Menus, FMenuPage& Page, const FMenuBox& Box, const FOption& Option, int32 Row, int32 RowHeight, bool bIsChosen)
		{
			const FFont& Font = Menus.Art.Font;
			const int32 Y = Box.Top + OptionY + Row * RowHeight;
			const uint8 Ink = bIsChosen ? MenuInk::Lit : MenuInk::Plain;
			DrawText(Page, Font, Option.Name, Box.Left + OptionX, Y, Ink);
			DrawText(Page, Font, Option.Value, Box.Right - OptionX - TextWidth(Font, Option.Value), Y, Ink);
		}

		/** Whether one of the values that change by themselves is another now. */
		bool TakeLiveValues(std::vector<FOption>& Options)
		{
			bool bChanged = false;
			for (FOption& Option : Options)
			{
				if (std::string Now = Option.Live ? Option.Live() : Option.Value; Now != Option.Value)
				{
					Option.Value = std::move(Now);
					bChanged = true;
				}
			}
			return bChanged;
		}
	}

	FMenuBox DrawOptionWindow(FMenus& Menus, std::string_view Title, int32 LineCount, int32 LineHeight)
	{
		constexpr int32 Left = 0x0c;
		constexpr int32 Middle = 0x62;
		constexpr int32 BottomRoom = 3;
		constexpr int32 TitleX = 0x12;

		const int32 Height = OptionY + LineCount * LineHeight + BottomRoom;
		const int32 Top = Middle - Height / 2;
		const FMenuBox Box{Left, Top, FMenuPage::Width - 1 - Left, Top + Height};
		DrawWindow(Menus.Screen.Work, Box, Menus.Tint);
		DrawText(Menus.Screen.Work, Menus.Art.Font, Title, Box.Left + TitleX, Box.Top + 1, MenuInk::Plain, ELetters::Mixed);
		return Box;
	}

	void MarkMoreLines(FMenuPage& Page, const FMenuBox& Box, bool bAbove, bool bBelow)
	{
		constexpr int32 FromEdge = 12;
		const int32 X = Box.Right - FromEdge;
		DrawMoreMark(Page, X, Box.Top + OptionY, true, bAbove ? MenuInk::Cursor : MenuInk::Black);
		DrawMoreMark(Page, X, Box.Bottom - FromEdge, false, bBelow ? MenuInk::Cursor : MenuInk::Black);
	}

	TScript<> RunOptionPage(FShellParts& Shell, std::string Title, std::function<std::vector<FOption>()> MakeOptions, std::function<void()> EachPicture)
	{
		FMenus& Menus = Shell.Menus;
		FMenuScreen& Screen = Menus.Screen;
		const FMenuPage Behind = Screen.Work;
		int32 Choice = 0;
		int32 First = 0;
		for (bool bGoesOn = true; bGoesOn;)
		{
			std::vector<FOption> Options = MakeOptions();
			TakeLiveValues(Options);
			const int32 Last = static_cast<int32>(Options.size()) - 1;
			Choice = std::min(Choice, Last);
			int32 Drawn = Choice;
			Screen.Work = Behind;
			const int32 Seen = std::min(Last + 1, MostSeen);
			const int32 RowHeight = RowHeightFor(Seen);
			const FMenuBox Box = DrawOptionWindow(Menus, Title, Seen, RowHeight);
			const auto Draw = [&](FMenuPage& Page, int32 Line)
			{ DrawOption(Menus, Page, Box, Options[static_cast<std::size_t>(Line)], Line - First, RowHeight, Line == Choice); };
			const auto DrawAll = [&](FMenuPage& Page)
			{
				First = std::min(std::clamp(First, Choice - Seen + 1, Choice), Last + 1 - Seen);
				for (int32 Line = First; Line < First + Seen; ++Line)
				{
					Draw(Page, Line);
				}
				MarkMoreLines(Page, Box, First > 0, First + Seen <= Last);
			};
			DrawAll(Screen.Work);
			co_await Screen.ShowWork();

			const auto Highlight = [&](FMenus& M) -> TScript<>
			{
				if (EachPicture)
				{
					EachPicture();
				}
				const bool bNewValues = TakeLiveValues(Options);
				if (!bNewValues && Choice != Drawn && Choice >= First && Choice < First + Seen)
				{
					Draw(M.Screen.Shown, Drawn);
					Draw(M.Screen.Shown, Choice);
				}
				else if (bNewValues || Choice != Drawn)
				{
					M.Screen.Shown.Fill({Box.Left + 5, Box.Top + 0x16, Box.Right - 5, Box.Bottom - 5}, MenuInk::Black);
					DrawAll(M.Screen.Shown);
				}
				Drawn = Choice;
				co_return;
			};
			const EMenuAnswer Answer = co_await RunChoice(Menus, Choice, Last, 0, Highlight);
			const FOption& Option = Options[static_cast<std::size_t>(Choice)];
			if (Option.bLeaves && Answer == EMenuAnswer::Chosen)
			{
				Option.Turn(1);
				bGoesOn = false;
			}
			else if (Option.Press && Answer == EMenuAnswer::Chosen)
			{
				Option.Press();
			}
			else if (Option.Turn && !Option.bLeaves && Answer != EMenuAnswer::Cancelled)
			{
				Option.Turn(Answer == EMenuAnswer::Left ? -1 : 1);
			}
			else if (Option.Open && Answer == EMenuAnswer::Chosen)
			{
				Screen.Work = Behind;
				co_await Option.Open();
			}
			else
			{
				bGoesOn = Answer != EMenuAnswer::Cancelled && Answer != EMenuAnswer::Chosen;
			}
		}
		Screen.Work = Behind;
		co_await Screen.ShowWork();
	}
}
