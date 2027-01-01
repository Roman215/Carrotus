#include "Jazz1/Menus/MenuBackground.h"

#include "Jazz1/Dice.h"
#include "Jazz1/Sines.h"

#include <cmath>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The top left corner of the pattern's part that shows, as its place in memory. */
		int32 Corner(double Row, double Column)
		{
			return static_cast<int32>(std::lround(static_cast<double>(std::lround(Row * 47 + 48) * 256) + Column * 48 + 48));
		}
	}

	void FMenuBackground::Begin(FDice& Dice)
	{
		constexpr int32 Half = PatternWidth / 2;
		constexpr int32 Depth = 0x1000;

		const std::size_t Start = Dice.Roll(Half);
		for (int32 Column = -Half; Column < Half; ++Column)
		{
			for (int32 Row = -Half; Row < Half; ++Row)
			{
				const int32 Rings = (std::abs(Row) / 2) * (std::abs(Column) / 2);
				const int16 Sum = static_cast<int16>(FullSine(Rings) + FullSine(Column * 16 + PatternWidth) + FullSine(Row * 16));
				const std::size_t Place = Start + static_cast<std::size_t>((Row + Half) * PatternWidth + Column + Half);
				Pattern[Place % Pattern.size()] = static_cast<int8>(Sum / Depth);
			}
		}
		Time = 0;
	}

	void FMenuBackground::Draw(FMenuPage& Page, const FMenuPage& Covered)
	{
		constexpr int32 LastNumber = 0x0f;
		constexpr int32 Mask = PatternWidth * PatternWidth - 1;

		const double T = Time;
		const int32 First = Corner(std::sin(T / 192), std::cos(T / 256));
		const int32 Second = Corner(std::cos(T / 128), std::sin(T / 144));
		for (int32 Y = Time & 1, Row = 0; Y < FMenuPage::Height; Y += 2, ++Row)
		{
			for (int32 X = -Page.Margin(); X < FMenuPage::Width + Page.Margin(); X += 2)
			{
				if (Covered.At(X, Y) + Covered.At(X + 1, Y) * 256 <= LastNumber * 256 + LastNumber)
				{
					const int32 Place = Row * PatternWidth + X / 2;
					const int32 Sum = Pattern[static_cast<std::size_t>((First + Place) & Mask)]
						+ Pattern[static_cast<std::size_t>((Second + Place) & Mask)];
					Page.Set(X, Y, static_cast<uint8>(Sum & LastNumber));
					Page.Set(X + 1, Y, static_cast<uint8>(Sum & LastNumber));
				}
			}
		}
		++Time;
	}
}
