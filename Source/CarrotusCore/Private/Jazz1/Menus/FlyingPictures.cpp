#include "Jazz1/Menus/FlyingPictures.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	FFlyingPicture MakeFlyingText(const FFont& Font, std::string_view Text, int32 Height, ELetters Letters, int32 Spacing)
	{
		FMenuPage Page(0);
		DrawText(Page, Font, Text, 0, 0, MenuInk::Plain, Letters, Spacing);
		FFlyingPicture Line{std::min(TextWidth(Font, Text, Letters), FMenuPage::Width), Height, {}};
		Line.Pixels.reserve(static_cast<std::size_t>(Line.Width * Line.Height));
		for (int32 Y = 0; Y < Line.Height; ++Y)
		{
			for (int32 X = 0; X < Line.Width; ++X)
			{
				Line.Pixels.push_back(Page.At(X, Y));
			}
		}
		return Line;
	}

	FFlyingPicture MakeTravelLine(const FFont& Font, std::string_view Text)
	{
		constexpr int32 LineHeight = 22;
		// The letters stand closer together than the line is measured.
		constexpr int32 Spacing = -1;
		constexpr uint8 FirstBright = 0xc0;
		FFlyingPicture Line = MakeFlyingText(Font, Text, LineHeight, ELetters::Mixed, Spacing);
		std::ranges::transform(Line.Pixels, Line.Pixels.begin(), [](uint8 Number) { return static_cast<uint8>(Number != 0 ? Number * 2 + FirstBright : 0); });
		return Line;
	}

	void DrawFlying(FMenuPage& Page, const FFlyingPicture& Picture, const FFlyingPlace& Place, bool bIsClear)
	{
		constexpr int32 One = 0x10000;
		if (Place.Width < 2 || Place.Height < 2 || Picture.Width == 0)
		{
			return;
		}
		const int32 StepX = Picture.Width * One / Place.Width;
		const int32 StepY = Picture.Height * One / Place.Height;
		const int32 Left = Place.MiddleX - Place.Width / 2;
		const int32 Top = Place.MiddleY - Place.Height / 2;
		for (int32 Y = 0; Y < Place.Height; ++Y)
		{
			const int32 Row = Y * StepY / One * Picture.Width;
			for (int32 X = 0; X < Place.Width / 2 * 2; ++X)
			{
				if (const uint8 Number = Picture.Pixels[static_cast<std::size_t>(Row + X * StepX / One)]; Number != 0 || !bIsClear)
				{
					Page.Set(Left + X, Top + Y, Number);
				}
			}
		}
	}
}
