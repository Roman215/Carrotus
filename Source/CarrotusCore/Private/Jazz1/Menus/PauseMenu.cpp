#include "Jazz1/Menus/PauseMenu.h"

#include <algorithm>
#include <array>
#include <span>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 TextX = 0x1e;
		constexpr uint8 Inside = 0x1f;
		/** The original moves its picture by so many pixels at a time, and the rest of the way by the camera's last bits. */
		constexpr int32 PixelsAtOnce = 4;
		constexpr int32 LineHeight = 12;

		using FLines = std::span<const EPauseLine>;

		FLines LinesOf(const IPauseOptions& Options)
		{
			using enum EPauseLine;
			static constexpr std::array Original{ContinueGame, SaveGame, LoadGame, Music, Effects, SlowMotion, Detail, QuitGame};
			static constexpr std::array Longer{ContinueGame, SaveGame, LoadGame, Music, Effects, SlowMotion, Detail, PortOptions, QuitGame};
			return Options.HasPortOptions() ? FLines(Longer) : FLines(Original);
		}

		/** Takes the end of a line away, in whole steps of the picture. */
		void ClearLine(FPlayWindow& Window, int32 Left, int32 Right, int32 Y, int32 Height, int32 CameraX)
		{
			const int32 First = Left / PixelsAtOnce * PixelsAtOnce - CameraX % PixelsAtOnce;
			const int32 Width = (Right - Left) / PixelsAtOnce * PixelsAtOnce;
			Window.Page.Fill({First, Y, First + Width - 1, Y + Height - 1}, Inside);
		}

		void DrawVolume(FPlayWindow& Window, int32 Volume, int32 X, int32 Y)
		{
			constexpr int32 PixelVolume = 8;
			constexpr int32 MostPixels = 32;
			constexpr int32 LastRow = 8;
			constexpr uint8 Bar = 0x10;

			Window.Page.Fill({X, Y, X + MostPixels - 1, Y + LastRow}, Inside);
			Window.Page.Fill({X, Y, X + Volume / PixelVolume - 1, Y + LastRow}, Bar);
		}

		void DrawLines(FMenus& Menus, FPlayWindow& Window, FLines Lines, EPauseLine Chosen, int32 CameraX, const IPauseOptions::FValues& Values)
		{
			constexpr int32 FirstRow = 0x2d;
			constexpr int32 VolumeX = 0x80;

			const FMenuWords& Words = Menus.Art.Words;
			const auto RowOf = [Lines](EPauseLine Line) { return FirstRow + static_cast<int32>(std::ranges::find(Lines, Line) - Lines.begin()) * LineHeight; };
			const auto Write = [&](EPauseLine Line, std::string_view Text)
			{
				WriteInPlayWindow(Window, Menus.Art.Font, Text, TextX, RowOf(Line), Line == Chosen ? EPlayInk::Chosen : EPlayInk::Plain);
			};
			const int32 BarX = VolumeX - CameraX % PixelsAtOnce;
			Write(EPauseLine::ContinueGame, Words.ContinueGame);
			Write(EPauseLine::SaveGame, Words.SaveGame);
			Write(EPauseLine::LoadGame, Words.LoadGame);
			ClearLine(Window, 0x82, 0xa6, RowOf(EPauseLine::SlowMotion), LineHeight, CameraX);
			Write(EPauseLine::SlowMotion, Values.bSlowMotion ? Words.SlowMotionOn : Words.SlowMotionOff);
			ClearLine(Window, TextX, 0x90, RowOf(EPauseLine::Detail), LineHeight, CameraX);
			Write(EPauseLine::Detail, Words.Details[static_cast<std::size_t>(Values.Detail)]);
			if (std::ranges::find(Lines, EPauseLine::PortOptions) != Lines.end())
			{
				Write(EPauseLine::PortOptions, "OPTIONS");
			}
			Write(EPauseLine::QuitGame, Words.QuitGame);
			Write(EPauseLine::Music, Words.Music);
			DrawVolume(Window, Values.MusicVolume, BarX, RowOf(EPauseLine::Music) + 1);
			Write(EPauseLine::Effects, Words.SoundEffects);
			DrawVolume(Window, Values.EffectVolume, BarX, RowOf(EPauseLine::Effects) + 1);
		}

		bool HasValue(EPauseLine Line)
		{
			return Line >= EPauseLine::Music && Line <= EPauseLine::Detail;
		}
	}

	TScript<EPauseLine> RunPauseMenu(FMenus& Menus, FPlayWindow& Window, int32 CameraX, IPauseOptions& Options)
	{
		constexpr FMenuBox OriginalBox{0x14, 0x14, 0xa8, 0x92};
		constexpr uint8 MoveSound = 27;
		constexpr uint8 BackSound = 10;

		const FLines Lines = LinesOf(Options);
		const int32 LineCount = static_cast<int32>(Lines.size());
		FMenuBox Box = OriginalBox;
		Box.Bottom += Options.HasPortOptions() ? LineHeight : 0;
		co_await OpenPlayWindow(Menus, Window, Box);
		WriteInPlayWindow(Window, Menus.Art.Font, Menus.Art.Words.PauseTitle, TextX, Box.Top + 1, EPlayInk::Plain);
		int32 Line = 0;
		while (true)
		{
			const EPauseLine Chosen = Lines[static_cast<std::size_t>(Line)];
			DrawLines(Menus, Window, Lines, Chosen, CameraX, Options.Values());
			const EPlayAnswer Answer = co_await MoveInPlayWindow(Menus, Line, LineCount);
			if (Answer == EPlayAnswer::Cancelled || (Answer == EPlayAnswer::Chosen && !HasValue(Chosen)))
			{
				if (Answer == EPlayAnswer::Cancelled)
				{
					Menus.Host.StartLevelSound(BackSound);
				}
				ClosePlayWindow(Window);
				co_return Answer == EPlayAnswer::Cancelled ? EPauseLine::ContinueGame : Chosen;
			}
			if (Answer == EPlayAnswer::Moved || Chosen == EPauseLine::Music || Chosen == EPauseLine::Effects)
			{
				Menus.Host.StartLevelSound(MoveSound);
			}
			if (Answer != EPlayAnswer::Moved && HasValue(Chosen))
			{
				Options.Turn(Chosen, Answer != EPlayAnswer::Left);
			}
		}
	}

	TScript<> ShowGreetings(FMenus& Menus, FPlayWindow& Window)
	{
		constexpr FMenuBox Box{0x14, 0x1e, 0xa8, 0x9c};
		constexpr int32 FirstRow = 0x41;
		constexpr int32 RowHeight = 10;

		const auto& Lines = Menus.Art.Words.Greetings;
		const auto Write = [&](std::size_t Line, int32 Y, EPlayInk Ink)
		{ WriteInPlayWindow(Window, Menus.Art.Font, Lines[Line], TextX, Y, Ink); };
		co_await OpenPlayWindow(Menus, Window, Box);
		Write(0, Box.Top + 1, EPlayInk::Plain);
		for (std::size_t Line = 1; Line < Lines.size(); ++Line)
		{
			const int32 Y = FirstRow + static_cast<int32>(Line - 1) * RowHeight;
			Write(Line, Y, Line + 1 == Lines.size() ? EPlayInk::Plain : EPlayInk::Typed);
		}
		co_await ClosePlayWindowAtAnyKey(Menus, Window);
	}
}
