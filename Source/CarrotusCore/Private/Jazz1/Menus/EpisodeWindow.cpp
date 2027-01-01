#include "Jazz1/Menus/EpisodeWindow.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Under the chosen line lies a bar in which its letters are dark. */
		void DrawBar(FMenuPage& Page, const FEpisodeLine& Line)
		{
			constexpr int32 BarHeight = 15;
			constexpr int32 BarWidth = 146;
			const uint8 Bar = Line.bIsOpen ? 0xf7 : 0xff;
			for (int32 Y = Line.Y + 2; Y < Line.Y + 2 + BarHeight; ++Y)
			{
				for (int32 X = Line.X + 6; X < Line.X + 6 + BarWidth; ++X)
				{
					Page.Set(X, Y, static_cast<uint8>(Bar - (Page.At(X, Y) & 7)));
				}
			}
		}
	}

	void ClearEpisodeLine(FMenuPage& Page, int32 X, int32 Y)
	{
		Page.Fill({X + 5, Y + 2, X + 0x97, Y + 0x10}, MenuInk::Black);
	}

	void DrawEpisodeLines(const FMenus& Menus, FMenuPage& Page, std::span<const FEpisodeLine> Lines, int32 Choice, int32 Last)
	{
		constexpr int32 KeyX = 6;
		constexpr int32 NameX = 0x18;
		constexpr int32 TextY = 4;
		for (int32 Index = 0; Index < static_cast<int32>(Lines.size()); ++Index)
		{
			const FEpisodeLine& Line = Lines[static_cast<std::size_t>(Index)];
			if (Index == Last)
			{
				ClearEpisodeLine(Page, Line.X, Line.Y);
			}
			const uint8 Ink = Line.bIsOpen ? MenuInk::Plain : MenuInk::Lit;
			DrawText(Page, Menus.Art.Font, Line.Key, Line.X + KeyX, Line.Y + TextY, Ink);
			DrawText(Page, Menus.Art.Font, Line.Name, Line.X + (Line.Key.empty() ? KeyX : NameX), Line.Y + TextY, Ink);
			if (Index == Choice)
			{
				DrawBar(Page, Line);
			}
		}
	}

	TScript<> OpenEpisodeWindow(FMenus& Menus, std::string Title, const FEpisodePictures& Pictures, int32 Picture, std::function<void(FMenuPage&)> Draw)
	{
		constexpr int32 FadeInSteps = 31;
		FMenuScreen& Screen = Menus.Screen;
		const FFont& Font = Menus.Art.Font;
		Screen.bIsMainMenu = false;
		Screen.Shown.Clear();
		Screen.Work.Clear();
		co_await Screen.MoveBackground(Screen.Work);
		co_await Screen.MoveBackground(Screen.Work);
		DrawPlainWindow(Screen.Work, EpisodeWindow);
		DrawText(Screen.Work, Font, Title, FMenuPage::Width / 2 - TextWidth(Font, Title, ELetters::Mixed) / 2, EpisodeWindow.Top, MenuInk::Plain, ELetters::Mixed);
		Screen.TakeOffSnow();
		Pictures.Draw(Screen.Work, Picture);
		const FMenuBox Frame = Pictures.Frame();
		DrawFrame(Screen.Work, Frame.Left, Frame.Top, Frame.Right - Frame.Left + 1, Frame.Bottom - Frame.Top + 1, MenuInk::Dark, MenuInk::Light);
		Draw(Screen.Work);
		co_await Screen.MoveBackground(Screen.Work);
		co_await Screen.MoveBackground(Screen.Work);
		Screen.Shown = Screen.Work;
		co_await Screen.FadeIn(FadeInSteps, Pictures.ColoursOf(Picture));
	}

	TScript<> LeaveEpisodeWindow(FMenus& Menus, int32 FadeSteps)
	{
		co_await Menus.Screen.FadeOut(FadeSteps);
		Menus.bIsMenuDrawn = false;
		Menus.bAreColoursSet = false;
	}
}
