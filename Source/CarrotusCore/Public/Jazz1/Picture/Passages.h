#pragma once

#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/Play.h"
#include "Presentation/Frame.h"

#include <array>

namespace Carrotus::Jazz1
{
	struct FPictureContext;

	/** Events that mean the block they stand on is in front. */
	namespace FrontEvent
	{
		inline constexpr uint8 Flickering = 0x7b;
		inline constexpr uint8 Whole = 0x7c;
		inline constexpr uint8 WithSky = 0x7d;
	}

	/**
	 * Walls that one can walk behind: blocks in front that are painted all over, though not all of them is ground. A player who wants
	 * that sees them paler than others, and through them what is behind.
	 */
	class FPassages
	{
	public:
		FPassages(const FLevel& Level, const FBlocks& Blocks, FImageSheet& Sheet);

		/** Whether a tile that shows this picture is part of such a wall. */
		bool IsWall(uint16 TileWord, uint8 Picture) const;
		/** Lays the pale wall over a block that is the latest item of the frame. */
		void MakePale(const FPictureContext& C, uint8 Picture) const;
		/** Draws the walls in a box of the level once more over all that moves behind them, faintly, and their ground as it is. */
		void AddInFront(const FPictureContext& C, const FBox& Seen) const;

		/** The colours of such walls, half of what they were and half of what is behind them. */
		static FColourSet Pale(const FColourSet& Colours, const FColour& Behind);

	private:
		/** What of a block one can walk behind, and what one can stand on; the rest of each is sky. */
		struct FWall
		{
			int32 Open = FFrameItem::None;
			int32 Ground = FFrameItem::None;
		};

		std::array<FWall, FBlocks::Count> Walls{};
	};
}
