#pragma once

#include "Levels/LevelMason.h"

namespace Carrotus
{
	/** What a wider view shows at a place in the stead of what is there. */
	struct FCover
	{
		enum class EKind : uint8
		{
			None,
			/** A block, by its number in the level's look. */
			Block,
			/** The sky as another place has it. */
			SkyOf,
		};

		EKind Kind = EKind::None;
		std::size_t Number = 0;
	};

	/**
	 * What a wider view shows where the original's never came: behind the walls of many levels there is nothing, or what their makers left there.
	 * Where it is nothing the walls go on, built of the level's own blocks as the level builds with them; what was left stays unseen.
	 */
	class FHiddenWalls
	{
	public:
		/**
		 * Places are where a player gets to, Seen is all that the original's view could show from there, and Noticed what it does not only have at its rim.
		 * Of a large emptiness whose smallest part is noticed the rest can be filled, where a game's levels lie inside of walls and not in the open.
		 */
		FHiddenWalls(const FLevelLook& InLook, const FLevelMason& InMason, const FTileSet& Places, const FTileSet& Seen, const FTileSet& Noticed, bool bFillsAroundNoticed);

		const std::vector<FCover>& Covers() const { return All; }

	private:
		using FArea = std::vector<std::size_t>;

		template <typename FDo>
		void ForAllNear(std::size_t Place, int32 Reach, FDo Do) const;
		template <typename FTake>
		void ForAllAreas(FTileSet Tiles, FTake Take) const;
		bool IsNear(std::size_t Place, const FTileSet& Of) const;
		bool IsBehindWalls(const FArea& Area, const FTileSet& Empty) const;
		FTileSet FindHollows(const FTileSet& Empty, const FTileSet& Places, const FTileSet& Noticed) const;
		void ClearSky(const FTileSet& Hollows, const FTileSet& Seen, FTileSet& Empty);
		FTileSet FindBuried(const FTileSet& Hollows, const FTileSet& Empty, const FTileSet& Seen, const FTileSet& InTheOpen) const;
		void Fill(const FTileSet& Hollows);
		void Smooth(const FTileSet& Buried, const FTileSet& InTheOpen);
		int32 BlockNow(std::size_t Place) const;
		FBlocksBeside BlocksBeside(std::size_t Place, const FTileSet* Known) const;
		bool IsCovered(std::size_t Place) const { return All[Place].Kind != FCover::EKind::None; }

		const FLevelLook& Look;
		const FLevelMason& Mason;
		bool bFillsAroundNoticed;
		std::vector<FCover> All;
	};
}
