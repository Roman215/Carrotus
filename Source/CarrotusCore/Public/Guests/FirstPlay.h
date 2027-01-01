#pragma once

#include "Guests/Blows.h"
#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/PlayState.h"

#include <array>
#include <vector>

namespace Carrotus::Guests
{
	/** A part of a level of the second game as large as a whole one of the first: that game's things live in it as they do at home. */
	struct FFirstRegion
	{
		/** The tile of the level it begins at. */
		int32 TileX = 0;
		int32 TileY = 0;
		Jazz1::FPlayState Play;
		std::array<FBlows, Jazz1::FPlayState::MostPlayers> Blows{};

		/** The same in pixels. */
		int32 Left() const { return TileX * Jazz1::FBlocks::Size; }
		int32 Top() const { return TileY * Jazz1::FBlocks::Size; }
	};

	/** What the first game's things have done to a player of the second that the player's own game does not know of. */
	struct FFirstVisitor
	{
		/** The region that has their shields and their bird. */
		int32 Home = 0;
		/** How far down they were after the latest step, in pixels. */
		int32 Y = 0;
		/** Steps their feet are still fast for. */
		int32 FastFeet = 0;
		/** What carries them, as they know it; 0 for nothing. */
		int32 StandsOn = 0;
		/** Something pushes them, or has done so a moment ago. */
		bool bPushed = false;
		/** A kick or a stomp of theirs was under way after the latest step. */
		bool bStruck = false;
	};

	/** What changes about the first game's things in a level of the second, most of which have none. */
	struct FFirstPlay
	{
		/** Tells which things those are: what is known of others means nothing for them. 0 for none. */
		uint32 Mark = 0;
		std::vector<FFirstRegion> Regions;
		std::array<FFirstVisitor, Jazz1::FPlayState::MostPlayers> Visitors{};
		/** How far below each of the level's shots one of Jazz's would fly, by their places. */
		std::vector<uint8> RowsBelow;
	};
}
