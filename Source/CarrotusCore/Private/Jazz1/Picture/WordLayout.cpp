#include "Jazz1/Picture/WordLayout.h"

namespace Carrotus::Jazz1
{
	int32 LetterOf(char Character)
	{
		constexpr int32 FirstDigit = FirstLetter + 26;
		constexpr int32 PercentSign = FirstLetter + 36;
		if (Character >= 'A' && Character <= 'Z')
		{
			return FirstLetter + Character - 'A';
		}
		if (Character >= 'a' && Character <= 'z')
		{
			return FirstLetter + Character - 'a';
		}
		if (Character >= '0' && Character <= '9')
		{
			return FirstDigit + Character - '0';
		}
		return Character == '%' ? PercentSign : NoLetter;
	}

	int32 LetterWidth(const FSpriteSet& Sprites, int32 Letter)
	{
		constexpr int32 SpaceWidth = 4 * PixelsPerColumn;
		return Letter == NoLetter ? SpaceWidth : Sprites.Width(Letter) * PixelsPerColumn;
	}

	int32 WidthOf(const FSpriteSet& Sprites, std::string_view Text)
	{
		int32 Sum = 0;
		for (const char Character : Text)
		{
			Sum += LetterWidth(Sprites, LetterOf(Character));
		}
		return Sum;
	}

	int32 StartOfCentred(const FSpriteSet& Sprites, std::string_view Text)
	{
		constexpr int32 MiddleColumn = 40;
		return (MiddleColumn - WidthOf(Sprites, Text) / PixelsPerColumn / 2) * PixelsPerColumn;
	}
}
