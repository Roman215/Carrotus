#include "Dissolve.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Clear = 0;
		constexpr uint8 Black = 0x1f;
	}

	FDissolve::FDissolve() : Pixels(static_cast<std::size_t>(PictureWidth) * PictureHeight, Clear) {}

	void FDissolve::Step()
	{
		constexpr int32 Steps = 8;
		constexpr int32 PlacesPerStep = 0x10000 / Steps;
		// The original counts places as its card does: four pixels side by side have one, and a row is a little longer than what is seen.
		constexpr int32 PlacesPerRow = 84;
		constexpr int32 PixelsPerPlace = 4;
		constexpr uint16 Start = 0x2b0f;
		constexpr uint32 Factor = 0x35c5;

		for (int32 Count = 0; Count < PlacesPerStep; ++Count)
		{
			Place = static_cast<uint16>(static_cast<uint16>(Place + Start) * Factor);
			const int32 X = (Place / PixelsPerPlace % PlacesPerRow) * PixelsPerPlace + Place % PixelsPerPlace;
			const int32 Y = Place / PixelsPerPlace / PlacesPerRow;
			if (X < PictureWidth)
			{
				Pixels[static_cast<std::size_t>(Y * PictureWidth + X)] = Black;
			}
		}
	}

	FPlayCover FDissolve::Cover() const
	{
		return {Pixels, {0, 0, PictureWidth, PlayHeight}, FInk::Clearing(Clear), true};
	}
}
