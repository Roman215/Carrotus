#include "Jazz1/Bonus/BonusView.h"

#include "Jazz1/Play/Play.h"
#include "Jazz1/Sines.h"

#include <cmath>
#include <numbers>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 SeesFrom = -0x28;
		constexpr int32 SeesTo = 0x1c2;

		/** Quarters of a pixel from the player to the middle of a tile. */
		int32 Across(uint32 From, int32 Tile)
		{
			return (Tile * BonusTileSize + BonusTileSize / 2) * 4 - static_cast<int32>(From >> 9);
		}

		int32 ViewSine(int32 Angle)
		{
			// Ground that spins can turn the player to a full circle, and past the original's sines lies another number.
			constexpr int32 PastSines = 0x0af0;
			return Angle == FBonusState::AngleCount ? PastSines : FullSine(Angle * 2);
		}

		template <typename TNumber>
		std::optional<FBonusPlace> Place(const FBonusView& View, int32 FromX, int32 FromY, int32 Margin)
		{
			constexpr int32 RowsEnd = 0xd2;
			const int32 Divisor = 0x400 - View.Height;
			const int32 Sine = ViewSine(View.Angle) / Divisor;
			const int32 Cosine = FullSine((View.Angle + FBonusState::AngleCount / 4) * 2) / Divisor;
			const int32 Depth = static_cast<TNumber>(FromX * Sine - FromY * Cosine) / 0x40;
			if (Depth < SeesFrom || Depth > SeesTo)
			{
				return std::nullopt;
			}
			const int32 Aside = static_cast<TNumber>(FromX * Cosine + FromY * Sine) / 0x40;
			const FBonusPlace Found{Aside * 0x32 / (Depth / 4 + 0x14) + PictureWidth / 2, 0x7e8 / (Depth + 0x29) + 0x70, Depth + BonusDepthOffset};
			if (Found.Y < 1 || Found.Y >= RowsEnd || Found.X <= -8 - Margin || Found.X >= PictureWidth + Margin)
			{
				return std::nullopt;
			}
			return Found;
		}
	}

	std::optional<FBonusPlace> PlaceInOriginal(const FBonusView& View, int32 Column, int32 Row)
	{
		const int32 FromX = Across(View.X, Column);
		const int32 FromY = Across(View.Y, Row);
		if (FromX >= SeesTo || FromX <= -SeesTo || FromY >= SeesTo || FromY <= -SeesTo)
		{
			return std::nullopt;
		}
		return Place<int16>(View, FromX, FromY, 0);
	}

	std::optional<FBonusPlace> PlaceInWide(const FBonusView& View, int32 Column, int32 Row, int32 Margin)
	{
		return Place<int32>(View, Across(View.X, Column), Across(View.Y, Row), Margin);
	}

	std::optional<FFinePlace> PlaceFinely(const FBonusSight& From, int32 Column, int32 Row, int32 Margin)
	{
		/** The largest size of the largest thing. */
		constexpr double Largest = 110;
		constexpr double RowsEnd = PictureHeight + Largest;
		const auto Away = [](double Now, int32 Tile) { return (Tile * BonusTileSize + BonusTileSize / 2) * 4 - Now / 512; };
		const double Turn = From.Angle * 2 * std::numbers::pi / FBonusState::AngleCount;
		const double Size = 32767 / (0x400 - From.Height) / 0x40;
		const double AwayX = Away(From.X, Column) * Size;
		const double AwayY = Away(From.Y, Row) * Size;
		const double Depth = AwayX * std::sin(Turn) - AwayY * std::cos(Turn);
		if (Depth < SeesFrom || Depth > SeesTo)
		{
			return std::nullopt;
		}
		const double Aside = AwayX * std::cos(Turn) + AwayY * std::sin(Turn);
		const FFinePlace Found{Aside * 0x32 / (Depth / 4 + 0x14) + PictureWidth / 2, 0x7e8 / (Depth + 0x29) + 0x70, Depth + BonusDepthOffset};
		if (Found.Y >= RowsEnd || Found.X <= -Largest - Margin || Found.X >= PictureWidth + Margin + Largest)
		{
			return std::nullopt;
		}
		return Found;
	}
}
