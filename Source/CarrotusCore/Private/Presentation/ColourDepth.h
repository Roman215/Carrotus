#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Types.h"
#include "Presentation/Frame.h"

#include <algorithm>
#include <array>

namespace Carrotus
{
	/** How much a view shows of what is behind a bubble, in steps of 31 (red, blue) and 63 (green) to the brightest. */
	namespace BubbleTint
	{
		inline constexpr int32 LessRed = 7;
		inline constexpr int32 MoreGreen = 7;
		inline constexpr int32 MoreBlue = 10;
	}

	/** Colours as every screen has them today. */
	struct FFullColour
	{
		using FPixel = FColour;
		static constexpr int32 Brightest = 255;
		static constexpr int32 Coarse = 31;
		static constexpr int32 Fine = 63;

		static FPixel Laid(const FColour& Own, const FInk& Ink, const FPixel& Below)
		{
			FPixel Mixed;
			for (std::size_t Part = 0; Part < Mixed.size(); ++Part)
			{
				Mixed[Part] = static_cast<uint8>(std::min((Own[Part] * Ink.Own + Below[Part] * Ink.Below + FInk::AllQuarters / 2) / FInk::AllQuarters, Brightest));
			}
			return Mixed;
		}

		/** From twice a colour. */
		static FPixel Halved(const std::array<int32, 3>& Twice)
		{
			return {static_cast<uint8>(Twice[0] / 2), static_cast<uint8>(Twice[1] / 2), static_cast<uint8>(Twice[2] / 2)};
		}

		/** Half of what is behind the water and half of its glint, and in the first rows some more, in steps of 63. */
		static FPixel Watered(const FPixel& Behind, const FColour& Glint, int32 Lighter)
		{
			constexpr std::array<int32, 3> Steps{Coarse * 2, Fine, Coarse};
			FPixel Mixed;
			for (std::size_t Part = 0; Part < Mixed.size(); ++Part)
			{
				Mixed[Part] = static_cast<uint8>(std::min((Behind[Part] + Glint[Part] + 1) / 2 + Lighter * Brightest / Steps[Part], Brightest));
			}
			return Mixed;
		}

		static FPixel Bubbled(const FPixel& Below)
		{
			return {static_cast<uint8>(std::max(Below[0] - BubbleTint::LessRed * Brightest / Coarse, 0)),
				static_cast<uint8>(std::min(Below[1] + BubbleTint::MoreGreen * Brightest / Fine, Brightest)),
				static_cast<uint8>(std::min(Below[2] + BubbleTint::MoreBlue * Brightest / Coarse, Brightest))};
		}

		/** The light counts 256 to a step of FFrameLight. */
		static FPixel Lit(const FPixel& Unlit, int32 Light)
		{
			constexpr int32 Full = FFrameLight::Full * 256;
			constexpr int32 WhitensFrom = (FFrameLight::Full - 2) * 256;
			constexpr int32 PerWhite = 1'019'773;
			const int32 White = Light > Full ? (Light - WhitensFrom) * (Light - WhitensFrom) / PerWhite : 0;
			FPixel Seen;
			for (std::size_t Part = 0; Part < Seen.size(); ++Part)
			{
				Seen[Part] = static_cast<uint8>(std::min((Unlit[Part] * Light + Full / 2) / Full + White, Brightest));
			}
			return Seen;
		}
	};

	/** Colours as the original has them in its 16-bit modes. */
	struct FHighColour
	{
		using FPixel = uint16;
		static constexpr int32 Red = 0xf800;
		static constexpr int32 Green = 0x07e0;
		static constexpr int32 Blue = 0x001f;

		static FPixel Packed(int32 R, int32 G, int32 B)
		{
			return static_cast<FPixel>(R >> 3 << 11 | G >> 2 << 5 | B >> 3);
		}

		static FPixel Laid(const FColour& Own, const FInk& Ink, FPixel Below)
		{
			const int32 Top = Packed(Own[0] * Ink.Own / FInk::AllQuarters, Own[1] * Ink.Own / FInk::AllQuarters, Own[2] * Ink.Own / FInk::AllQuarters);
			const int32 Rest = Ink.Below == 0 ? 0 : Ink.Below == 1 ? Below >> 2 & 0x39e7 : Ink.Below == 2 ? Below >> 1 & 0x7bef : Below;
			return static_cast<FPixel>(std::min((Top & Red) + (Rest & Red), Red) | std::min((Top & Green) + (Rest & Green), Green) | std::min((Top & Blue) + (Rest & Blue), Blue));
		}

		static FPixel Halved(const std::array<int32, 3>& Twice)
		{
			return static_cast<FPixel>(Twice[0] >> 4 << 11 | Twice[1] >> 3 << 5 | Twice[2] >> 4);
		}

		static FPixel Watered(FPixel Behind, const FColour& Glint, int32 Lighter)
		{
			constexpr int32 Halves = 0x7bef;
			const int32 Sum = (Behind >> 1 & Halves) + (Packed(Glint[0], Glint[1], Glint[2]) >> 1 & Halves);
			return static_cast<FPixel>(std::min((Sum & Red) + (Lighter / 2 << 11), Red) | std::min((Sum & Green) + (Lighter << 5), Green) | std::min((Sum & Blue) + Lighter, Blue));
		}

		static FPixel Bubbled(FPixel Below)
		{
			return static_cast<FPixel>(std::max((Below & Red) - (BubbleTint::LessRed << 11), 0) | std::min((Below & Green) + (BubbleTint::MoreGreen << 5), Green) |
				std::min((Below & Blue) + BubbleTint::MoreBlue, Blue));
		}

		static FPixel Lit(FPixel Unlit, int32 Light)
		{
			constexpr int32 Half = FFrameLight::Full / 2;
			constexpr int32 Most = 31;
			constexpr int32 Highest = 0x1ee;
			const int32 Level = Light >> 9;
			const auto Seen = [&](int32 Part)
			{
				const int32 Whiter = Level > Half ? (Level - Half + 1) * (Level - Half + 1) / 2 : 0;
				return std::min(Part * Level / 2 + Whiter, Highest);
			};
			// The lowest of green's bits is not looked at, but it comes out again.
			return static_cast<FPixel>(Seen(Unlit >> 11) >> 4 << 11 | Seen(Unlit >> 6 & Most) >> 3 << 5 | Seen(Unlit & Blue) >> 4);
		}
	};
}
