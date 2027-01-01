#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Formats/Font.h"
#include "Jazz1/Menus/MenuPage.h"

#include <array>
#include <string>
#include <string_view>

namespace Carrotus::Jazz1
{
	/** The numbers the menus use of any colours: they are the same in all of their pictures. */
	namespace MenuInk
	{
		inline constexpr uint8 Black = 0x10;
		inline constexpr uint8 Light = 0xf1;
		inline constexpr uint8 Dark = 0xf2;
		inline constexpr uint8 Cursor = 0xf6;
		/** Added to a letter's own numbers: how it looks where it is not, or where it is. */
		inline constexpr uint8 Plain = 0;
		inline constexpr uint8 Lit = 8;
	}

	enum class ELetters : uint8
	{
		/** Small letters look like capitals. */
		Capitals,
		/** They are letters of their own. */
		Mixed,
	};

	/** Where a font has a character. */
	uint8 LetterOf(char Character, ELetters Letters);
	/** Spacing is added to the room between two letters. */
	void DrawText(FMenuPage& Page, const FFont& Font, std::string_view Text, int32 X, int32 Y, uint8 Ink, ELetters Letters = ELetters::Capitals,
		int32 Spacing = 0);
	int32 TextWidth(const FFont& Font, std::string_view Text, ELetters Letters = ELetters::Capitals);
	std::string InCapitals(std::string Text);
	/** As much of a text as the original's screen is wide enough for. */
	std::string Shortened(const FFont& Font, std::string Text, ELetters Letters = ELetters::Mixed, int32 Widest = FMenuPage::Width - 16);

	/** A line around a box, light where the light falls on it. */
	void DrawFrame(FMenuPage& Page, int32 X, int32 Y, int32 Width, int32 Height, uint8 UpperLeft, uint8 LowerRight);

	/** A small arrow up or down, seven columns about X and four rows from Y on: there is more of a list that way. */
	void DrawMoreMark(FMenuPage& Page, int32 X, int32 Y, bool bUp, uint8 Number);

	/** What each number becomes behind the glass of a window. */
	using FMenuTint = std::array<uint8, 256>;
	/** The same colours at half their brightness, as near as they come. */
	FMenuTint MakeTint(const FColourSet& Colours);
	/** A black window with a rim of glass, wide at the top for the title. */
	void DrawWindow(FMenuPage& Page, const FMenuBox& Box, const FMenuTint& Tint);
	/** The same with a rim of one colour. */
	void DrawPlainWindow(FMenuPage& Page, const FMenuBox& Box);
}
