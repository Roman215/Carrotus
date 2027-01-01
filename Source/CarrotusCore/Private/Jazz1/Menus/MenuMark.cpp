#include "MenuMark.h"

#include "Jazz1/Menus/MenuDrawing.h"
#include "Jazz1/Picture/Shades.h"
#include "Shell/PortMark.h"
#include "Shell/UpdateCheck.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The letters' numbers in the picture, which are not the menu's; those of a letter are the last sixteen there. */
		constexpr uint8 LettersFrom = PortMarkColours;
		constexpr uint8 InLetter = 0x0f;
		constexpr std::size_t LastSixteen = 0xf0;
	}

	void FMenuMark::Step(FUpdateCheck& Updates, const FFont& Font, const FColourSet& MenuColours)
	{
		++Steps;
		if (const std::string Now = LineOfPortMark(Updates); Now != Line)
		{
			Line = Now;
			Write(Font);
		}
		const bool bHasNews = !Updates.Newer().empty();
		Shown.Colours = bHasNews ? Shining(Plain, Steps) : Plain;
		const FColourSet Menu = InFullShades(MenuColours);
		for (std::size_t Number = 0; Number + (bHasNews ? MenuInk::Lit : 0) <= InLetter; ++Number)
		{
			Shown.Colours[LettersFrom + Number] = Menu[LastSixteen + Number + (bHasNews ? MenuInk::Lit : 0)];
		}
	}

	void FMenuMark::Write(const FFont& Font)
	{
		constexpr int32 FromLeft = 3;
		const FColouredPicture Mark = PortMarkFor(EGame::Jazz1);
		Plain = Mark.Colours;
		int32 LineHeight = 0;
		for (const char Letter : Line)
		{
			const FPackedPicture& Picture = Font.Letters[LetterOf(Letter, ELetters::Capitals)];
			LineHeight = std::max<int32>(LineHeight, Picture.IsEmpty() ? 0 : static_cast<int32>(Picture.Pixels.size()) / Picture.Width);
		}
		Shown.Width = std::max(Mark.Width, FromLeft + TextWidth(Font, Line));
		Shown.Height = Mark.Height + LineHeight;
		Shown.Pixels.assign(static_cast<std::size_t>(Shown.Width) * static_cast<std::size_t>(Shown.Height), 0);
		const auto Put = [this](int32 X, int32 Y, uint8 Number) { Shown.Pixels[static_cast<std::size_t>(Y * Shown.Width + X)] = Number; };
		for (int32 Place = 0; Place < Mark.Width * Mark.Height; ++Place)
		{
			Put(Place % Mark.Width, Place / Mark.Width, Mark.Pixels[static_cast<std::size_t>(Place)]);
		}
		int32 X = FromLeft;
		for (const char Character : Line)
		{
			const uint8 Letter = LetterOf(Character, ELetters::Capitals);
			const FPackedPicture& Picture = Font.Letters[Letter];
			for (int32 Place = 0; Place < static_cast<int32>(Picture.Pixels.size()); ++Place)
			{
				if (const uint8 Number = Picture.Pixels[static_cast<std::size_t>(Place)]; Number != 0)
				{
					Put(X + Place % Picture.Width, Mark.Height + Place / Picture.Width, static_cast<uint8>(LettersFrom + (Number & InLetter)));
				}
			}
			X += Font.Advance(Letter);
		}
	}
}
