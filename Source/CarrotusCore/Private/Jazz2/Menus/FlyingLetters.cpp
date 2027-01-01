#include "FlyingLetters.h"

#include "Foundation/FixedSine.h"
#include "Jazz2/Play/StepContext.h"
#include "Jazz2/Picture/LetterPictures.h"
#include "Jazz2/Picture/ViewContext.h"
#include "ZoomedLetters.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 PlaceBits = 6;
		constexpr int32 FountainBits = 12;
		constexpr int32 WholePixel = 1 << PlaceBits;
		constexpr int32 ShadowBelow = 4;

		/** Whole pixels, rounded towards 0. */
		int32 WholeOf(int32 Place, int32 Bits)
		{
			return Place / (1 << Bits);
		}

		void Draw(const FDrawContext& C, const FWrittenLetter& Letter, int32 X, int32 Y, bool bShadow)
		{
			FFrameItem& Item = C.Add(ViewLayer::Screen, C.Images.Sprite(Letter.Number));
			Item.X = X;
			Item.Y = Y;
			Item.Key = Letter.Key;
			if (bShadow)
			{
				CastShadow(C, Item);
				Item.OffsetY = ShadowBelow;
			}
			else
			{
				InkLetter(C, Item, Letter.Colour, Letter.Grey);
			}
		}
	}

	void FFlyingLetters::Begin(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck)
	{
		const auto Throw = [&Luck](uint32 Mask) { return static_cast<int32>(Luck.Next() & Mask); };
		const int32 Width = Field.Width * WholePixel;
		const int32 Height = Field.Height * WholePixel;
		const bool bBelow = Way == EWay::Corner && Throw(1) == 0;
		const bool bRight = Way == EWay::Corner && Throw(1) == 0;
		const auto BeyondAnEdge = [&Throw] { return Throw(0xf) < 7 ? 2 : -1; };
		const int32 TimesX = Way == EWay::Edges ? BeyondAnEdge() : 0;
		const int32 TimesY = Way == EWay::Edges ? BeyondAnEdge() : 0;
		for (std::size_t Index = 0; Index < Letters.size(); ++Index)
		{
			const int32 X = (Letters[Index].X - Field.X) * WholePixel;
			const int32 Y = Letters[Index].Y * WholePixel;
			FFlight& Flight = Flights[Index];
			switch (Way)
			{
			case EWay::Corner:
				Flight = {X / 4 + (bRight ? Width : 0), Y / 4 + (bBelow ? Height : 0), 0, 0};
				break;
			case EWay::Middle:
				Flight = {Width / 2, Height / 2, X - Width / 2, Y - Height / 2};
				break;
			case EWay::Edges:
				Flight = {X * TimesX, Y * TimesY, (X - X * TimesX) / 3, (Y - Y * TimesY) / 3};
				break;
			case EWay::Anywhere:
				Flight.X = Throw(0x3f) * Field.Width;
				Flight.Y = Throw(0x3f) * Field.Height;
				Flight.SpeedX = Throw(0x7ff) - 0x3ff;
				Flight.SpeedY = Throw(0x7ff) - 0x3ff;
				break;
			case EWay::Swapped:
				Flight = {X, Y, 0, 0};
				Flight.SpeedX = Throw(0x7ff) - 0x3ff;
				Flight.SpeedY = Throw(0x7ff) - 0x3ff;
				break;
			default:
				break;
			}
		}
	}

	void FFlyingLetters::BeginSwapped(FRandomNumbers& Luck)
	{
		const auto Speed = [&Luck] { return static_cast<int32>(Luck.Next() & 0x1fff) - 0xfff; };
		for (FFlight& Flight : Flights)
		{
			if ((Luck.Next() & 7) == 7 && Flights.size() > 1)
			{
				FFlight& Other = Flights[(Luck.Next() & 0x7fff) % (Flights.size() - 1)];
				std::swap(Flight.X, Other.X);
				std::swap(Flight.Y, Other.Y);
				Flight.SpeedX = Speed();
				Flight.SpeedY = Speed();
				Other.SpeedX = Speed();
				Other.SpeedY = Speed();
			}
		}
	}

	void FFlyingLetters::Spring(const FBox& Field, std::span<const FWrittenLetter> Letters)
	{
		constexpr int32 Strongest = 0x400;
		for (std::size_t Index = 0; Index < Letters.size(); ++Index)
		{
			FFlight& Flight = Flights[Index];
			const auto Pull = [Strongest](int32 Place, int32& Now, int32& Speed)
			{
				Speed = (Speed * 3 + std::clamp(Place - Now, -Strongest, Strongest)) / 4;
				Now += Speed;
			};
			Pull((Letters[Index].X - Field.X) * WholePixel, Flight.X, Flight.SpeedX);
			Pull(Letters[Index].Y * WholePixel, Flight.Y, Flight.SpeedY);
		}
	}

	bool FFlyingLetters::StepSpiral(const FBox& Field, std::span<const FWrittenLetter> Letters, int32 Passed)
	{
		constexpr int32 Lasts = 0x400;
		if (Passed > Lasts)
		{
			return false;
		}
		const int32 Angle = Passed * Passed / 256;
		const int32 Across = Passed * Cosine(Angle) / Lasts;
		const int32 Down = Passed * Sine(Angle) / Lasts;
		for (std::size_t Index = 0; Index < Letters.size(); ++Index)
		{
			const int32 X = Letters[Index].X - Field.X - Field.Width / 2;
			const int32 Y = Letters[Index].Y - Field.Height / 2;
			// In 64ths, from 65536ths.
			Flights[Index] = {(Down * Y + Across * X + Field.Width * 0x8000) / 0x400, (Across * Y - Down * X + Field.Height * 0x8000) / 0x400, 0, 0};
		}
		return true;
	}

	bool FFlyingLetters::StepSpring(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck, bool bFirst, int32 Passed)
	{
		constexpr int32 StandsUntil = 0x30;
		const bool bSwapped = Way == EWay::Swapped;
		if (bFirst)
		{
			Begin(Field, Letters, Luck);
			if (bSwapped)
			{
				BeginSwapped(Luck);
				return true;
			}
		}
		const int32 Time = Passed / 16;
		if (Time >= (bSwapped ? 0x5d : 0x41))
		{
			return false;
		}
		if (!bSwapped || Time >= StandsUntil)
		{
			Spring(Field, Letters);
		}
		return true;
	}

	bool FFlyingLetters::StepFountain(const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck)
	{
		constexpr int32 LastThrown = 0x20;
		constexpr int32 Last = 0x48;
		constexpr int32 FountainPixel = 1 << FountainBits;
		constexpr int32 ToFountain = FountainBits - PlaceBits;
		constexpr int32 Falls = 0x1800;
		if (Pictures > LastThrown)
		{
			PartBits = PlaceBits;
			Spring(Field, Letters);
			return Pictures <= Last;
		}
		for (std::size_t Index = 0; Index < Letters.size(); ++Index)
		{
			FFlight& Flight = Flights[Index];
			const int32 X = Letters[Index].X - Field.X;
			const int32 Y = Letters[Index].Y;
			if (Pictures == 0)
			{
				const int32 Middle = Field.Width * FountainPixel / 2;
				const int32 Below = (Field.Height + static_cast<int32>(Luck.Next() & 0xff) * 4) * FountainPixel;
				Flight = {Middle, Below, (X * FountainPixel - Middle) / LastThrown, (Y * FountainPixel - Below - LastThrown * LastThrown * Falls / 2) / LastThrown};
			}
			else if (Pictures == LastThrown)
			{
				Flight.X = WholeOf(Flight.X, ToFountain);
				Flight.Y = WholeOf(Flight.Y, ToFountain);
				Flight.SpeedX = (Flight.X - X) / WholePixel;
				Flight.SpeedY = (Flight.Y - Y) / WholePixel;
			}
			else
			{
				Flight.X += Flight.SpeedX;
				Flight.Y += Flight.SpeedY;
				Flight.SpeedY += Falls;
			}
		}
		// As the throw ends the original goes over to other units a picture too early: all letters are in the corner for that one.
		PartBits = FountainBits;
		return true;
	}

	bool FFlyingLetters::DrawZoomed(const FDrawContext& C, const FBox& Field, std::span<const FWrittenLetter> Letters)
	{
		constexpr int32 Lasts = 0x40;
		constexpr int32 AsItIs = 0x10000;
		const int32 Zoom = Way == EWay::Shrink ? (Lasts - Pictures - 1) * 0x4000 : (Pictures + 1) * 0x400;
		if (Way == EWay::Shrink ? Zoom < AsItIs : Zoom >= AsItIs)
		{
			return false;
		}
		const auto Place = [Zoom](int32 At, int32 Size) { return static_cast<int32>(int64{At - Size / 2} * Zoom / AsItIs) + Size / 2; };
		for (const FWrittenLetter& Letter : Letters)
		{
			DrawZoomedLetter(C, Letter, Field.X + Place(Letter.X - Field.X, Field.Width), Place(Letter.Y, Field.Height), Zoom / 0x100);
		}
		return true;
	}

	void FFlyingLetters::Step(const FDrawContext& C, const FBox& Field, std::span<const FWrittenLetter> Letters, FRandomNumbers& Luck, int32 Milliseconds)
	{
		const bool bFirst = !Since;
		const int32 Passed = Milliseconds - Since.value_or(Milliseconds);
		Since = Milliseconds - Passed;
		Flights.resize(std::max(Flights.size(), Letters.size()));
		bool bFlies = false;
		switch (Way)
		{
		case EWay::Shrink:
		case EWay::Grow:
			if (DrawZoomed(C, Field, Letters))
			{
				++Pictures;
				return;
			}
			break;
		case EWay::Fountain:
			bFlies = StepFountain(Field, Letters, Luck);
			break;
		case EWay::Spiral:
			bFlies = StepSpiral(Field, Letters, Passed);
			break;
		default:
			bFlies = StepSpring(Field, Letters, Luck, bFirst, Passed);
			break;
		}
		Pictures += bFlies ? 1 : 0;
		// Shadows never lie on letters.
		for (const bool bShadow : {true, false})
		{
			for (std::size_t Index = 0; Index < Letters.size(); ++Index)
			{
				const FWrittenLetter& Letter = Letters[Index];
				if (!bFlies)
				{
					Draw(C, Letter, Letter.X * Pixel, Letter.Y * Pixel, bShadow);
					continue;
				}
				// What is left of a pixel is cut off towards the corner, as the original does.
				const auto Placed = [this](int32 Place) { return (Place < 0 ? Place + (1 << PartBits) - 1 : Place) * (Pixel >> PartBits); };
				const FFlight& Flight = Flights[Index];
				Draw(C, Letter, Field.X * Pixel + Placed(Flight.X), Placed(Flight.Y), bShadow);
			}
		}
	}
}
