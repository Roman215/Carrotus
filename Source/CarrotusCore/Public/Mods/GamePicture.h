#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <bitset>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Mods
{
	/** How the picture of a file may differ in size from the game's: not at all, or cell by cell, each grown about its middle or from its left upper corner. */
	enum class EGrowth : uint8
	{
		None,
		AboutMiddle,
		FromCorner,
	};

	/** Some of the 256 numbers of colours. */
	using FColourNumbers = std::bitset<256>;
	inline FColourNumbers NumbersBelow(std::size_t End) { return ~FColourNumbers() >> (FColourNumbers().size() - End); }
	/** Those that a picture's pixels have. */
	CARROTUSCORE_API FColourNumbers NumbersIn(std::span<const int16> Pixels);

	/** A picture of a game's as a file shows it: the numbers of its colours, row by row. */
	struct FGamePicture
	{
		/** A pixel that shows what is behind. */
		static constexpr int16 Clear = -1;

		/** Its file's path among the pictures, without the ending. */
		std::string Name;
		int32 Width = 0;
		int32 Height = 0;
		std::vector<int16> Pixels;
		/** The colours it is shown in, and the game's own where a palette stands in for them. */
		FColourSet Colours{};
		FColourSet OwnColours{};
		/** What is painted anew takes only colours of these numbers: others may move, or change with the level. */
		FColourNumbers Steady = ~FColourNumbers();
		/** Unless a file with the game's own palette names one by its number. */
		bool bTakesNumbers = true;
		bool bCanBeClear = true;

		EGrowth Growth = EGrowth::None;
		/** Cells beside and below each other, where it has several. */
		int32 Across = 1;
		int32 Down = 1;

		/** Gives a changed one to the game. */
		std::function<void(const FGamePicture&)> Put;

		int32 CellWidth() const { return Width / Across; }
		int32 CellHeight() const { return Height / Down; }
	};

	/** Colours that a file can stand in for, a picture of 16 by 16 pixels. */
	struct FGamePalette
	{
		std::string Name;
		FColourSet* Colours = nullptr;
		/** They count from 0 to 63 each, as old screens took them. */
		bool bInSixtyFour = false;
	};

	/** The picture as a file. */
	CARROTUSCORE_API std::vector<uint8> WriteFile(const FGamePicture& Picture);
	CARROTUSCORE_API std::vector<uint8> WriteFile(const FGamePalette& Palette);
	/** What a file of changes clears a pixel with. */
	inline constexpr FColour ClearsInChanges{255, 0, 128};
	/** Only the pixels Is shows otherwise than Was; nothing where there are none. */
	CARROTUSCORE_API std::optional<std::vector<uint8>> WriteChanges(const FGamePicture& Was, const FGamePicture& Is);
	CARROTUSCORE_API std::optional<std::vector<uint8>> WriteChanges(const FColourSet& Was, const FGamePalette& Is);
	/** The same of a file that is seen in colours of its own, any there are: they stay what they are. Why not, where the file cannot be used. */
	CARROTUSCORE_API TResult<std::optional<std::vector<uint8>>> WriteChanges(const FGamePicture& Was, std::span<const uint8> Is);

	/**
	 * Takes a file's pixels for a picture's. One that shows no change keeps its number, as several can stand for one colour.
	 * In a file of changes a clear pixel changes nothing, and one of a colour of its own (255, 0, 128) clears. Why not, and nothing changed, where
	 * the file cannot be used.
	 */
	CARROTUSCORE_API std::optional<FError> LayOver(FGamePicture& Picture, std::span<const uint8> File, bool bOnlyChanges);
	/** A clear pixel changes nothing. */
	CARROTUSCORE_API std::optional<FError> LayOver(const FGamePalette& Palette, std::span<const uint8> File);

	/** The picture in another size, as its growth allows; nothing where it does not. */
	CARROTUSCORE_API std::optional<FGamePicture> InSize(const FGamePicture& Picture, int32 Width, int32 Height);
}
