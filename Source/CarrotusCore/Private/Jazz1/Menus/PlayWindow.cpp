#include "Jazz1/Menus/PlayWindow.h"

#include "Jazz1/Menus/MenuDrawing.h"

#include <algorithm>
#include <optional>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Inside = 0x1f;
		constexpr uint8 Light = 0x0d;
		constexpr uint8 Dark = 0x0f;
		constexpr int32 SpaceWidth = 8;

		/** Over a level there are letters and digits alone; any other character is a space. */
		bool IsWritten(char Character)
		{
			return (Character >= 'A' && Character <= 'Z') || (Character >= 'a' && Character <= 'z') || (Character >= '0' && Character <= '9');
		}
	}

	void DrawPlayFrame(FMenuPage& Page, const FMenuBox& Box, uint8 UpperLeft, uint8 LowerRight)
	{
		constexpr uint8 Corner = 1;

		Page.Fill({Box.Left, Box.Top, Box.Left, Box.Bottom - 1}, UpperLeft);
		Page.Fill({Box.Right, Box.Top, Box.Right, Box.Bottom - 1}, LowerRight);
		Page.Fill({Box.Left, Box.Top, Box.Right, Box.Top}, UpperLeft);
		Page.Fill({Box.Left, Box.Bottom, Box.Right, Box.Bottom}, LowerRight);
		if (UpperLeft < LowerRight)
		{
			Page.Set(Box.Left, Box.Top, Corner);
		}
		if (LowerRight < UpperLeft)
		{
			Page.Set(Box.Right, Box.Bottom, Corner);
		}
	}

	TScript<> OpenPlayWindow(FMenus& Menus, FPlayWindow& Window, FMenuBox Box)
	{
		constexpr int32 GrowthsPerPicture = 4;
		constexpr int32 RimWidth = 4;
		constexpr int32 TitleHeight = 0x15;

		const int32 MiddleX = Box.Left + (Box.Right - Box.Left) / 2;
		const int32 MiddleY = Box.Top + (Box.Bottom - Box.Top) / 2;
		const int32 Growths = std::max(MiddleX - Box.Left, MiddleY - Box.Top);
		for (int32 Growth = 0; Growth < Growths; ++Growth)
		{
			Window.Covered = {std::max(MiddleX - Growth, Box.Left), std::max(MiddleY - Growth, Box.Top),
				std::min(MiddleX + 1 + Growth, Box.Right), std::min(MiddleY + 1 + Growth, Box.Bottom)};
			Window.Page.Fill(Window.Covered, Inside);
			if ((Growth + 1) % GrowthsPerPicture == 0)
			{
				co_await Menus.Screen.Retrace();
			}
		}
		Window.Covered = Box;
		Window.Page.Fill(Box, Inside);
		DrawPlayFrame(Window.Page, Box, Light, Dark);
		DrawPlayFrame(Window.Page, {Box.Left + RimWidth, Box.Top + TitleHeight, Box.Right - RimWidth, Box.Bottom - RimWidth}, Dark, Light);
	}

	void ClosePlayWindow(FPlayWindow& Window)
	{
		Window.Page.Clear();
		Window.Covered = {0, 0, -1, -1};
	}

	int32 WriteInPlayWindow(FPlayWindow& Window, const FFont& Font, std::string_view Text, int32 X, int32 Y, EPlayInk Ink)
	{
		constexpr uint8 FirstOfLetters = 0xf0;
		constexpr std::array<uint8, 8> Greys{0x0f, 0x0d, 0x0b, 0x09, 0x06, 0x04, 0x02, 0x00};
		constexpr std::array<uint8, 8> FaintGreys{0x0f, 0x0e, 0x0d, 0x0c, 0x0a, 0x09, 0x08, 0x07};
		constexpr std::array<uint8, 4> FirstNumbers{0x00, 0x20, 0x30, 0x00};
		const std::array<uint8, 8>& Shades = Ink == EPlayInk::Faint ? FaintGreys : Greys;

		for (const char Character : Text)
		{
			if (!IsWritten(Character))
			{
				X += SpaceWidth;
				continue;
			}
			const FPackedPicture& Picture = Font.Letters[LetterOf(Character, ELetters::Mixed)];
			for (std::size_t Place = 0; Place < Picture.Pixels.size(); ++Place)
			{
				if (const auto Shade = static_cast<std::size_t>(Picture.Pixels[Place] - FirstOfLetters); Shade < Greys.size())
				{
					const int32 At = static_cast<int32>(Place);
					Window.Page.Set(X + At % Picture.Width, Y + At / Picture.Width,
						static_cast<uint8>(FirstNumbers[static_cast<std::size_t>(Ink)] + Shades[Shade]));
				}
			}
			X += Picture.IsEmpty() ? SpaceWidth : Picture.Width + 1;
		}
		return X;
	}

	TScript<> ClosePlayWindowAtAnyKey(FMenus& Menus, FPlayWindow& Window)
	{
		Menus.Keys.Forget();
		do
		{
			co_await Menus.Screen.NextCount();
		} while (!Menus.Keys.IsAnyWaiting());
		Menus.Keys.Forget();
		ClosePlayWindow(Window);
	}

	TScript<EPlayAnswer> MoveInPlayWindow(FMenus& Menus, int32& Line, int32 LineCount)
	{
		FMenuKeys& Keys = Menus.Keys;
		const int32 LastLine = LineCount - 1;
		while (true)
		{
			co_await Menus.Screen.NextCount();
			std::optional<EPlayAnswer> Answer;
			if (Keys.Take(MenuKey::Escape))
			{
				Answer = EPlayAnswer::Cancelled;
			}
			else if (Keys.Take(MenuKey::Right))
			{
				Answer = EPlayAnswer::Right;
			}
			else if (Keys.Take(MenuKey::Left))
			{
				Answer = EPlayAnswer::Left;
			}
			else if (Keys.Take(MenuKey::Down))
			{
				Line = Line == LastLine ? 0 : Line + 1;
				Answer = EPlayAnswer::Moved;
			}
			else if (Keys.Take(MenuKey::Up))
			{
				Line = Line == 0 ? LastLine : Line - 1;
				Answer = EPlayAnswer::Moved;
			}
			else if (Keys.Take(MenuKey::Space | MenuKey::Enter))
			{
				Answer = EPlayAnswer::Chosen;
			}
			if (Answer)
			{
				co_return *Answer;
			}
		}
	}
}
