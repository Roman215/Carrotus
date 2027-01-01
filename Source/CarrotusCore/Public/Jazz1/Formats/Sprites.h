#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"
#include "Presentation/Box.h"

#include <array>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The game's and the world's sprites, then its letters. What a level was brought from other worlds has the numbers after them. */
	inline constexpr int32 SpriteCount = 294;
	inline constexpr int32 FirstLetter = 256;
	/** Those of a world have these numbers. The others are the same in all of them, whichever file they come from. */
	constexpr bool IsOfWorld(std::size_t Sprite) { return (Sprite >= 22 && Sprite <= 40) || (Sprite >= 231 && Sprite < 254); }
	/** Sprites are made of cells of four pixels side by side. */
	inline constexpr int32 PixelsPerColumn = 4;

	/** A picture in place of a sprite's own that reaches out of its box. What touches the sprite goes by the box all the same. */
	struct FLargerPicture
	{
		/** From the box's left upper corner. */
		FBox Box;
		std::vector<int16> Pixels;
	};

	struct FSprite
	{
		/** A pixel that lets the picture behind it through. */
		static constexpr int16 Clear = -1;

		uint8 Columns = 0;
		uint8 Rows = 0;
		/** Kept as whole planes. Only these can stand between columns: the others the original copies four pixels at a time. */
		bool bPlanes = false;
		/** Palette numbers, row by row, four to a column. */
		std::vector<int16> Pixels;
		/** Shown instead of them where it is there. */
		std::shared_ptr<const FLargerPicture> Larger;

		/** What is shown of it, from its left upper corner, and the pixels of that. */
		FBox ShownBox() const { return Larger != nullptr ? Larger->Box : FBox{0, 0, Columns * PixelsPerColumn, Rows}; }
		const std::vector<int16>& ShownPixels() const { return Larger != nullptr ? Larger->Pixels : Pixels; }
	};

	/** Every sprite a world is played with. */
	struct FSpriteSet
	{
		std::vector<FSprite> Sprites;
		/** How many the world's own file speaks of. */
		int32 WorldCount = 0;
		/** Those that are the world's own and not the game's. */
		std::vector<bool> bOfWorld;
		/** What a sprite lost of its left and upper edge when it was cut to size, in columns and rows. */
		std::vector<uint8> EdgeColumns;
		std::vector<uint8> EdgeRows;

		FSpriteSet() { Resize(SpriteCount); }
		void Resize(std::size_t Count)
		{
			Sprites.resize(Count);
			bOfWorld.resize(Count);
			EdgeColumns.resize(Count);
			EdgeRows.resize(Count);
		}

		int32 Width(int32 Sprite) const { return Sprites[static_cast<std::size_t>(Sprite)].Columns; }
		int32 Height(int32 Sprite) const { return Sprites[static_cast<std::size_t>(Sprite)].Rows; }
	};

	/** Reads MAINCHAR.000, FONTS.000 and SPRITES.www; the world's sprites take the place of the game's. */
	CARROTUSCORE_API TResult<FSpriteSet> ReadSprites(
		std::span<const uint8> Main, std::span<const uint8> Letters, std::span<const uint8> World);
}
