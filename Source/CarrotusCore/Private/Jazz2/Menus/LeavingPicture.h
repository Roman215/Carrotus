#pragma once

#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/ProgramTables.h"

#include <array>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	/** The last picture of all: the players' thanks over a ground that flows like silk, with the names of all who made the game going by. */
	class FLeavingPicture
	{
	public:
		static constexpr int32 Width = 640;
		static constexpr int32 Height = 480;
		/** So long black discs grow over it from the upper left once the player has left. */
		static constexpr int32 LeavesFor = 3 * 1024;

		static TResult<FLeavingPicture> Read(const FDataLibrary& Data, const FProgramTables& Tables);

		/** The picture after so many milliseconds, and as many since the player has left, or none. */
		const FScreenPicture& Show(int32 Shown, int32 Left);

	private:
		static constexpr int32 TileSide = 32;
		using FTile = std::array<uint8, TileSide * TileSide>;

		void StepGround(int32 Time);
		void MixColours(int32 Left);
		void FillWithGround(FTile& Tile, int32 X, int32 Y) const;
		void FillWithNames(FTile& Tile, int32 X, int32 Y, int32 Lines) const;
		/** Puts one of the packed tiles over what is there. */
		void Put(FTile& Tile, int32 Number) const;

		/** Where each tile begins, and the tiles: runs that are copied, that shine through, or that tint what is below. */
		std::vector<int32> Places;
		std::vector<uint8> Tiles;
		/** What becomes of a number below one that shines through. */
		std::vector<uint8> Mixed;
		FScreenPicture Silk;
		FScreenPicture Names;
		std::array<uint8, 33> Fade{};
		/** The brightest and the darkest colour of the ground. */
		std::array<FColour, 2> OfGround{};
		/** The ground in points of 2 by 2 pixels. */
		std::vector<uint8> Ground;
		FScreenPicture Picture;
	};
}
