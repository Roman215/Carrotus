#include "Jazz1/Bonus/BonusPicture.h"

#include <algorithm>
#include <format>
#include <string_view>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Digit by digit as the original does it, which has its own way with a time below nothing: a pause can lead there. */
		std::string TimeText(int32 Seconds)
		{
			const auto Digit = [](int32 Value) { return static_cast<char>('0' + Value); };
			return {Digit(Seconds / 60), ':', Digit(Seconds % 60 / 10), Digit(Seconds % 10)};
		}

		/** Which letter of the sprites it is, or none. */
		int32 LetterOf(char Letter)
		{
			constexpr std::string_view Others = ":!/.";
			if (Letter >= 'A' && Letter <= 'Z')
			{
				return Letter - 'A';
			}
			if (Letter >= 'a' && Letter <= 'z')
			{
				return Letter - 'a';
			}
			if (Letter >= '0' && Letter <= '9')
			{
				return Letter - '0' + 26;
			}
			const std::size_t Place = Others.find(Letter);
			return Place == std::string_view::npos ? -1 : static_cast<int32>(Place) + 36;
		}
	}

	void FBonusPicture::WipeWords(FBonusPage& Page, int32 Columns)
	{
		constexpr int32 FirstRow = 19;
		constexpr int32 Pairs = 8;
		constexpr int32 Cell = 4;
		const int32 RowEnd = Page.RowEnd() - Page.FirstColumn();
		for (int32 Pair = 0; Pair < Pairs && Columns > 0; ++Pair, --Columns)
		{
			const int32 Way = Columns * Cell;
			if (Way >= RowEnd)
			{
				continue;
			}
			uint8* Left = Page.At(Page.FirstColumn(), FirstRow + 2 * Pair);
			std::copy(Left + Way, Left + RowEnd, Left);
			// Off by a cell, and what leaves the row on the right goes on in the next.
			uint8* Right = Page.At(Page.FirstColumn(), FirstRow + 2 * Pair + 1) + Cell;
			std::copy_backward(Right + Way, Right + RowEnd, Right + RowEnd + Way);
		}
	}

	void FBonusPicture::Write(FBonusPage& Page, const std::string& Text, int32 X, int32 Y) const
	{
		constexpr int32 SpaceWidth = 12;
		for (const char Letter : Text)
		{
			const int32 Number = LetterOf(Letter);
			const auto Index = static_cast<std::size_t>(World.Sprites.FirstLetter + Number);
			if (Number < 0 || Index >= World.Sprites.Sprites.size())
			{
				X += SpaceWidth;
				continue;
			}
			const FBonusSprite& Sprite = World.Sprites.Sprites[Index];
			DrawSprite(Page, Sprite, X, Y);
			X += Sprite.Advance;
		}
	}

	void FBonusPicture::WriteOnBoth(const std::string& Text, int32 X, int32 Y)
	{
		for (FBonusPage& Page : Pages)
		{
			Write(Page, Text, X, Y);
		}
	}

	void FBonusPicture::WriteTime(int32 Seconds)
	{
		WriteOnBoth(TimeText(Seconds), 0xe6, 0);
	}

	/** How many gems there are to get. */
	void FBonusPicture::WriteTask()
	{
		WriteOnBoth(std::format("{}{}{}", Words.Get, World.Map.Gems, Words.Gems), 0x50, 0x14);
	}

	void FBonusPicture::WriteCounts(const FBonusState& State, const FBonusOutput& Output)
	{
		if (Output.bTimeWritten)
		{
			WriteTime(State.SecondsShown);
		}
		if (Output.bGemsWritten)
		{
			WriteOnBoth(std::format("!{:02}/{:02}", State.GemsShown, World.Map.Gems), 0, 0);
		}
	}
}
