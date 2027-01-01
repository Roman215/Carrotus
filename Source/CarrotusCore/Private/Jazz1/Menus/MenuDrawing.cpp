#include "Jazz1/Menus/MenuDrawing.h"

#include "Jazz1/ClosestColour.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 NoLetter = 0x7f;

		void TintBox(FMenuPage& Page, const FMenuBox& Box, const FMenuTint& Tint)
		{
			for (int32 Y = Box.Top; Y <= Box.Bottom; ++Y)
			{
				for (int32 X = Box.Left; X <= Box.Right; ++X)
				{
					Page.Set(X, Y, Tint[Page.At(X, Y)]);
				}
			}
		}

		constexpr int32 RimWidth = 4;
		constexpr int32 TitleHeight = 0x15;

		FMenuBox InsideOf(const FMenuBox& Box)
		{
			return {Box.Left + RimWidth, Box.Top + TitleHeight, Box.Right - RimWidth, Box.Bottom - RimWidth};
		}
	}

	uint8 LetterOf(char Character, ELetters Letters)
	{
		constexpr uint8 LetterOfA = 0x01;
		constexpr uint8 LetterOfSmallA = 0x1b;
		constexpr uint8 LetterOfZero = 0x35;
		constexpr uint8 FirstSign = 0x3f;
		constexpr std::string_view FirstSigns = "[]<>";
		constexpr uint8 SecondSign = 0x65;
		constexpr std::string_view SecondSigns = ",.?-+=!#%&();:'\"";

		if (Character >= 'A' && Character <= 'Z')
		{
			return static_cast<uint8>(LetterOfA + (Character - 'A'));
		}
		if (Character >= 'a' && Character <= 'z')
		{
			return static_cast<uint8>((Letters == ELetters::Mixed ? LetterOfSmallA : LetterOfA) + (Character - 'a'));
		}
		if (Character >= '0' && Character <= '9')
		{
			return static_cast<uint8>(LetterOfZero + (Character - '0'));
		}
		if (const std::size_t Sign = FirstSigns.find(Character); Sign != std::string_view::npos)
		{
			return static_cast<uint8>(FirstSign + Sign);
		}
		const std::size_t Sign = SecondSigns.find(Character);
		return Sign != std::string_view::npos ? static_cast<uint8>(SecondSign + Sign) : NoLetter;
	}

	void DrawText(FMenuPage& Page, const FFont& Font, std::string_view Text, int32 X, int32 Y, uint8 Ink, ELetters Letters,
		int32 Spacing)
	{
		for (const char Character : Text)
		{
			const uint8 Letter = LetterOf(Character, Letters);
			const FPackedPicture& Picture = Font.Letters[Letter];
			for (std::size_t Place = 0; Place < Picture.Pixels.size(); ++Place)
			{
				if (const uint8 Pixel = Picture.Pixels[Place]; Pixel != 0)
				{
					const int32 At = static_cast<int32>(Place);
					Page.Set(X + At % Picture.Width, Y + At / Picture.Width, static_cast<uint8>(Pixel + Ink));
				}
			}
			X += Font.Advance(Letter) + Spacing;
		}
	}

	int32 TextWidth(const FFont& Font, std::string_view Text, ELetters Letters)
	{
		int32 Width = 0;
		for (const char Character : Text)
		{
			Width += Font.Advance(LetterOf(Character, Letters));
		}
		return Width;
	}

	void DrawMoreMark(FMenuPage& Page, int32 X, int32 Y, bool bUp, uint8 Number)
	{
		constexpr int32 HalfWidth = 3;
		for (int32 Row = 0; Row <= HalfWidth; ++Row)
		{
			const int32 Half = bUp ? Row : HalfWidth - Row;
			Page.Fill({X - Half, Y + Row, X + Half, Y + Row}, Number);
		}
	}

	std::string InCapitals(std::string Text)
	{
		std::ranges::transform(Text, Text.begin(), [](char Letter) { return Letter >= 'a' && Letter <= 'z' ? static_cast<char>(Letter - 'a' + 'A') : Letter; });
		return Text;
	}

	std::string Shortened(const FFont& Font, std::string Text, ELetters Letters, int32 Widest)
	{
		while (!Text.empty() && (Text.back() == ' ' || TextWidth(Font, Text, Letters) > Widest))
		{
			Text.pop_back();
		}
		return Text;
	}

	void DrawFrame(FMenuPage& Page, int32 X, int32 Y, int32 Width, int32 Height, uint8 UpperLeft, uint8 LowerRight)
	{
		const int32 Right = X + Width - 1;
		const int32 Bottom = Y + Height - 1;
		Page.Fill({X, Y, Right, Y}, UpperLeft);
		Page.Fill({X, Y + 1, X, Bottom - 1}, UpperLeft);
		Page.Fill({Right, Y + 1, Right, Bottom - 1}, LowerRight);
		Page.Fill({X, Bottom, Right, Bottom}, LowerRight);
		if (UpperLeft >= LowerRight)
		{
			Page.Set(X, Y, static_cast<uint8>(UpperLeft + 1));
		}
		if (static_cast<int8>(UpperLeft - LowerRight) < 0)
		{
			Page.Set(Right, Bottom, static_cast<uint8>(LowerRight + 1));
		}
	}

	FMenuTint MakeTint(const FColourSet& Colours)
	{
		// The first sixteen belong to the background, whose numbers all become the same.
		constexpr std::size_t BackgroundCount = 16;
		constexpr uint8 BackgroundTint = 0x22;
		constexpr uint8 Brightest = 0x3f;
		constexpr int32 Half = 0x80;

		FColourSet Choice = Colours;
		std::fill_n(Choice.begin(), BackgroundCount, FColour{Brightest, Brightest, Brightest});
		FMenuTint Tint{};
		std::ranges::transform(Choice, Tint.begin(), [&Choice](const FColour& Colour) { return ClosestToShare(Choice, Colour, Half); });
		std::fill_n(Tint.begin(), BackgroundCount, BackgroundTint);
		return Tint;
	}

	void DrawWindow(FMenuPage& Page, const FMenuBox& Box, const FMenuTint& Tint)
	{
		const FMenuBox Inside = InsideOf(Box);
		Page.Fill(Inside, MenuInk::Black);
		DrawFrame(Page, Inside.Left, Inside.Top, Box.Right - Box.Left - 7, Box.Bottom - Box.Top - 0x18, MenuInk::Light, MenuInk::Dark);
		TintBox(Page, {Inside.Left, Box.Bottom - 3, Inside.Right, Box.Bottom}, Tint);
		TintBox(Page, {Box.Left, Inside.Top, Box.Left + 3, Box.Bottom}, Tint);
		TintBox(Page, {Box.Right - 3, Inside.Top, Box.Right, Box.Bottom}, Tint);
		TintBox(Page, {Box.Left, Box.Top, Box.Right, Inside.Top - 1}, Tint);
		DrawFrame(Page, Box.Left, Box.Top - 1, Box.Right - Box.Left + 2, Box.Bottom - Box.Top + 2, MenuInk::Dark, MenuInk::Light);
	}

	void DrawPlainWindow(FMenuPage& Page, const FMenuBox& Box)
	{
		constexpr uint8 Rim = 0x15;
		constexpr uint8 RimLight = 0x24;
		constexpr uint8 RimDark = 0x1c;
		constexpr uint8 RimCorner = 0x38;

		const FMenuBox Inside = InsideOf(Box);
		Page.Fill(Inside, MenuInk::Black);
		Page.Fill({Inside.Left, Box.Bottom - 3, Inside.Right, Box.Bottom}, Rim);
		Page.Fill({Box.Left, Inside.Top, Box.Left + 3, Box.Bottom}, Rim);
		Page.Fill({Box.Right - 3, Inside.Top, Box.Right, Box.Bottom}, Rim);
		Page.Fill({Box.Left, Box.Top, Box.Right, Inside.Top - 1}, Rim);
		DrawFrame(Page, Inside.Left, Inside.Top, Box.Right - Box.Left - 7, Box.Bottom - Box.Top - 0x18, RimDark, RimLight);
		DrawFrame(Page, Box.Left, Box.Top - 1, Box.Right - Box.Left + 2, Box.Bottom - Box.Top + 2, RimLight, RimDark);
		Page.Set(Box.Left, Box.Top - 1, RimCorner);
		Page.Set(Inside.Right, Inside.Bottom, RimCorner);
	}
}
