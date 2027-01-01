#pragma once

#include "Foundation/Types.h"

#include <algorithm>
#include <span>
#include <vector>

namespace Carrotus
{
	/** Pictures made of colour numbers, side by side on one sheet that a graphics card holds as a single texture. */
	class FImageSheet
	{
	public:
		static constexpr int32 Width = 2048;

		struct FPlace
		{
			int32 X = 0;
			int32 Y = 0;
			int32 Width = 0;
			int32 Height = 0;
		};

		/** Many pictures are about to come, of so many pixels: they are put there faster. */
		CARROTUSCORE_API void Expect(std::size_t PixelCount);
		/** Puts a picture on the sheet, row by row as given, and says its number. */
		CARROTUSCORE_API int32 Add(int32 ImageWidth, int32 ImageHeight, std::span<const uint8> ImagePixels);

		/** An image's pixels as they were given. */
		CARROTUSCORE_API std::vector<uint8> Copy(int32 Image) const;

		/** Puts other pixels in the place of an image. */
		CARROTUSCORE_API void Replace(int32 Image, std::span<const uint8> ImagePixels);

		/** Keeps rows free, below all images there are, for those that every step makes anew. */
		CARROTUSCORE_API void SetAside(int32 Rows);
		/** Makes room for a step's images: the numbers of the last step's mean nothing from here on. */
		CARROTUSCORE_API void ClearAside();
		/** Puts an image there and says its number; there is none where the room has run out. */
		CARROTUSCORE_API int32 AddAside(int32 ImageWidth, int32 ImageHeight, std::span<const uint8> ImagePixels);
		/** The rows of this step's images, and how many steps there have been. */
		FPlace UsedAside() const { return {0, AsideTop, Width, AsideRow.Top + AsideRow.Height - AsideTop}; }
		uint32 AsideCount() const { return Asides; }

		/** An image that has been replaced, and which of all replacements was its latest, counted from 1. */
		struct FReplaced
		{
			int32 Image = 0;
			uint32 Latest = 0;
		};
		std::span<const FReplaced> AllReplaced() const { return Replaced; }
		/** How many replacements there have been. */
		uint32 ReplacedCount() const { return Replacements; }

		/** All that are there to stay: those of a step's own come behind them. */
		int32 ImageCount() const { return static_cast<int32>(std::min(Places.size(), FirstAside)); }
		const FPlace& Place(int32 Image) const { return Places[static_cast<std::size_t>(Image)]; }
		int32 Height() const { return static_cast<int32>(Pixels.size()) / Width; }
		uint8 At(int32 X, int32 Y) const { return Pixels[static_cast<std::size_t>(Y * Width + X)]; }
		std::span<const uint8> AllPixels() const { return Pixels; }

	private:
		/** A row being filled: its top, its height and its next free column. */
		struct FFilledRow
		{
			int32 Top = 0;
			int32 Height = 0;
			int32 Next = 0;
		};

		/** Finds room for an image after the ones a row has, or in a new row. */
		static FPlace PlaceIn(FFilledRow& Row, int32 ImageWidth, int32 ImageHeight);
		void Write(const FPlace& At, std::span<const uint8> ImagePixels);

		std::vector<uint8> Pixels;
		std::vector<FPlace> Places;
		std::vector<FReplaced> Replaced;
		uint32 Replacements = 0;
		FFilledRow LastRow;

		static constexpr std::size_t NoneAside = static_cast<std::size_t>(-1);
		std::size_t FirstAside = NoneAside;
		int32 AsideTop = 0;
		FFilledRow AsideRow;
		uint32 Asides = 0;
	};
}
