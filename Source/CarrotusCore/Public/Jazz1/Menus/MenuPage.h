#pragma once

#include "Foundation/Types.h"
#include "Presentation/ColouredPicture.h"

#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A part of a page, from its first column and row to its last. */
	struct FMenuBox
	{
		int32 Left = 0;
		int32 Top = 0;
		int32 Right = 0;
		int32 Bottom = 0;
	};

	/** A picture that lies over a page in colours of its own, and where its corner is. */
	struct FPicturePutOn
	{
		std::shared_ptr<const FColouredPicture> Picture;
		int32 X = 0;
		int32 Y = 0;
	};

	/**
	 * A picture in memory, as large as the screen: what the menus are put together on. Where the screen is wider than the
	 * original's it has a margin on both sides; column 0 stays where it was.
	 */
	class FMenuPage
	{
	public:
		static constexpr int32 Width = 320;
		static constexpr int32 Height = 200;

		/** The margin is a whole number of pairs of columns. */
		CARROTUSCORE_API explicit FMenuPage(int32 InMargin);

		int32 Margin() const { return SideWidth; }
		int32 FullWidth() const { return Width + 2 * SideWidth; }
		/** Row by row, each from the first column of the margin on. */
		std::span<const uint8> Pixels() const { return Numbers; }

		/** Another margin; what the page showed stays where it was, and nothing is where there was no margin before. */
		CARROTUSCORE_API void SetMargin(int32 InMargin);

		uint8 At(int32 X, int32 Y) const { return Holds(X, Y) ? Numbers[Index(X, Y)] : uint8{0}; }
		/** What lies outside is lost. */
		void Set(int32 X, int32 Y, uint8 Number)
		{
			if (Holds(X, Y))
			{
				Numbers[Index(X, Y)] = Number;
			}
		}

		CARROTUSCORE_API void Clear();
		CARROTUSCORE_API void Fill(const FMenuBox& Box, uint8 Number);
		CARROTUSCORE_API void Copy(const FMenuPage& From, const FMenuBox& Box);
		/** Puts a picture as wide and high as the screen in its middle, with nothing in the margins. */
		CARROTUSCORE_API void ShowPicture(std::span<const uint8> Picture);

		/** Goes along where the page is copied as a whole, and with what else is on it. */
		FPicturePutOn Over;

	private:
		bool Holds(int32 X, int32 Y) const { return X >= -SideWidth && X < Width + SideWidth && Y >= 0 && Y < Height; }
		std::size_t Index(int32 X, int32 Y) const { return static_cast<std::size_t>(Y * FullWidth() + SideWidth + X); }

		int32 SideWidth;
		std::vector<uint8> Numbers;
	};
}
