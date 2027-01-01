#pragma once

#include "Jazz1/Play/Play.h"
#include "Jazz2/Play/Game.h"

namespace Carrotus::Guests
{
	/** From the corner a player of the first game is measured from to the middle of one of the second, standing on the same ground. */
	inline constexpr int32 AsideOfCorner = 16;
	inline constexpr int32 BelowCorner = 10;

	/**
	 * A level of the first game in the terms of the second: as solid as it is there, and with what it has of that game's things, though nobody wakes them here. There are no
	 * others but those that somebody makes on this ground.
	 */
	class FGuestGround
	{
	public:
		/** FirstJazz is nothing unless it is he who plays. */
		FGuestGround(Jazz2::FProgramTables Tables, Jazz2::FAnimationBank Bank, std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz);

		/** Room is how many things there can be at a time. */
		void Begin(const Jazz1::FLevel& Level, std::size_t Room = Jazz2::FPlayState::ObjectsAlone);
		/** The second game's words for the tiles, as a level has them in Lent: without those for another difficulty. */
		void TakeLent(std::span<const uint32> Words, Jazz1::EDifficulty Difficulty);
		/** Brings what is around the player to where play has it: blocks break and open, and water rises. With shots about it is all that is in sight. */
		void Follow(const Jazz1::FPlayWorld& Level, const Jazz1::FPlayState& Play, bool bForShots);

		Jazz2::FPlayWorld World;
		Jazz2::FPlayState State;
		Jazz2::FPlayOutput Output;

	private:
		void MakeSolid(std::size_t Block, const std::array<uint8, 8>& Cells);
		/** Takes the tiles from one place to another, as far as the level has them. */
		void TakeTiles(const Jazz1::FPlayState& Play, int32 FirstX, int32 FirstY, int32 LastX, int32 LastY);

		/** Every tile has been taken once in this level. */
		bool bIsWhole = false;
	};
}
