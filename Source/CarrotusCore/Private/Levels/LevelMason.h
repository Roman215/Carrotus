#pragma once

#include "Levels/TileGrid.h"

#include <array>
#include <vector>

namespace Carrotus
{
	/** What a block is, one of those a level is built of. */
	struct FBlockLook
	{
		/** Nothing but sky. */
		bool bIsBlank = false;
		/** With hardly a speck of sky in it. */
		bool bIsFilled = false;
		/** Solid in some of its cells, and in all of them. */
		bool bIsGround = false;
		bool bIsWhole = false;
		/** One that stands for others, or moves, is nothing to build with. */
		bool bCanBuild = true;
	};

	/** What stands where in a level, and where nothing does. */
	struct FLevelLook
	{
		FLevelLook(const FTileGrid& InGrid, std::vector<FBlockLook> InBlocks) : Grid(InGrid), Blocks(std::move(InBlocks)), BlockAt(InGrid.Count()), Empty(InGrid.Count()) {}

		void Put(std::size_t Place, std::size_t Block)
		{
			BlockAt[Place] = static_cast<uint16>(Block);
			if (Blocks[Block].bIsBlank)
			{
				Empty.Add(Place);
			}
		}
		const FBlockLook& At(std::size_t Place) const { return Blocks[BlockAt[Place]]; }

		FTileGrid Grid;
		std::vector<FBlockLook> Blocks;
		std::vector<uint16> BlockAt;
		FTileSet Empty;
	};

	/** What stands on the four sides of a tile, in the order of ESide; none where that is not known. */
	using FBlocksBeside = std::array<int32, 4>;
	inline constexpr int32 UnknownBlock = -1;

	/** Goes on building as a level is built: beside a block comes what stands there most often elsewhere. */
	class FLevelMason
	{
	public:
		explicit FLevelMason(const FLevelLook& Look);

		bool HasStones() const { return bHasStones; }
		/** Whether a block is the end of the ground on one of its sides, the top of a floor or the face of a wall; what is thin like a pillar is not. */
		bool IsFace(std::size_t Block, std::size_t Side) const { return EndsAt(Block, Side) && !EndsAt(Block, OtherSideOf(Side)); }
		int32 Choose(const FBlocksBeside& Beside) const;
		/** Beside how many of its neighbours a block stands elsewhere in the level too. */
		int32 Fitting(int32 Block, const FBlocksBeside& Beside) const;

	private:
		/** A block that is met beside another, and how often. */
		struct FMet
		{
			uint16 Block = 0;
			uint32 Times = 0;
		};

		void PickStones(const FLevelLook& Look);
		bool EndsAt(std::size_t Block, std::size_t Side) const { return NoGround[Side][Block] * 2 > Uses[Block]; }
		/** Whether a block hardly ever stands anywhere else, like those with the lower end of a floor's grass. */
		bool GoesUnderFloor(std::size_t Block) const { return UnderFloor[Block] * 8 > Uses[Block] * 7; }

		std::vector<uint32> Uses;
		/** How often no full block of ground lies on top of one. */
		std::vector<uint32> UnderFloor;
		/** How often there is no ground on each side of one. */
		std::array<std::vector<uint32>, 4> NoGround;
		/** All that is met on each side of one. */
		std::array<std::vector<std::vector<FMet>>, 4> Met;
		std::vector<bool> IsStone;
		int32 CommonestStone = 0;
		bool bHasStones = false;
	};
}
