#include "Levels/HiddenWalls.h"

#include <algorithm>

namespace Carrotus
{
	/** Does something with each tile so near to another, itself among them. */
	template <typename FDo>
	void FHiddenWalls::ForAllNear(std::size_t Place, int32 Reach, FDo Do) const
	{
		const int32 TileX = Look.Grid.ColumnOf(Place);
		const int32 TileY = Look.Grid.RowOf(Place);
		for (int32 X = std::max(TileX - Reach, 0); X <= std::min(TileX + Reach, Look.Grid.Columns - 1); ++X)
		{
			for (int32 Y = std::max(TileY - Reach, 0); Y <= std::min(TileY + Reach, Look.Grid.Rows - 1); ++Y)
			{
				Do(Look.Grid.PlaceOf(X, Y));
			}
		}
	}

	/** Sorts some tiles into areas that hang together by their sides, and hands them on one by one. */
	template <typename FTake>
	void FHiddenWalls::ForAllAreas(FTileSet Tiles, FTake Take) const
	{
		FArea Area;
		const auto Add = [&](std::size_t Place) {
			if (Place != FTileGrid::NoPlace && Tiles.Has(Place))
			{
				Tiles.Remove(Place);
				Area.push_back(Place);
			}
		};
		for (std::size_t First = 0; First < Look.Grid.Count(); ++First)
		{
			Area.clear();
			Add(First);
			for (std::size_t Next = 0; Next < Area.size(); ++Next)
			{
				std::ranges::for_each(Look.Grid.SidesOf(Area[Next]), Add);
			}
			if (!Area.empty())
			{
				Take(Area);
			}
		}
	}

	FHiddenWalls::FHiddenWalls(const FLevelLook& InLook, const FLevelMason& InMason, const FTileSet& Places, const FTileSet& Seen, const FTileSet& Noticed, bool bInFillsAroundNoticed)
		: Look(InLook)
		, Mason(InMason)
		, bFillsAroundNoticed(bInFillsAroundNoticed)
		, All(InLook.Grid.Count())
	{
		FTileSet Empty = Look.Empty;
		ClearSky(FindHollows(Empty, Places, Noticed), Seen, Empty);
		const FTileSet Hollows = FindHollows(Empty, Places, Noticed);
		const FTileSet InTheOpen = Places | (Empty - Hollows);
		const FTileSet Buried = FindBuried(Hollows, Empty, Seen, InTheOpen);
		if (Mason.HasStones())
		{
			Fill(Hollows | Buried);
			Smooth(Buried, Around(Look.Grid, InTheOpen, 1, 1));
		}
	}

	bool FHiddenWalls::IsNear(std::size_t Place, const FTileSet& Of) const
	{
		bool bNear = false;
		ForAllNear(Place, 1, [&](std::size_t Near) { bNear = bNear || Of.Has(Near); });
		return bNear;
	}

	/** Whether an emptiness lies behind walls, and not among far hills or in a gap between two pillars. */
	bool FHiddenWalls::IsBehindWalls(const FArea& Area, const FTileSet& Empty) const
	{
		std::ptrdiff_t Walls = 0;
		std::ptrdiff_t Outlines = 0;
		bool bWide = false;
		for (const std::size_t Place : Area)
		{
			bool bAllEmpty = true;
			ForAllNear(Place, 1, [&](std::size_t Near) { bAllEmpty = bAllEmpty && Empty.Has(Near); });
			bWide = bWide || bAllEmpty;
			for (const std::size_t Side : Look.Grid.SidesOf(Place))
			{
				if (Side != FTileGrid::NoPlace && !Empty.Has(Side))
				{
					(Look.At(Side).bIsGround || Look.At(Side).bIsFilled ? Walls : Outlines) += 1;
				}
			}
		}
		return bWide && Walls > Outlines;
	}

	/** The emptinesses the original's view does not come to, or only with a corner; in some games also the rest of a large one it shows a little of. */
	FTileSet FHiddenWalls::FindHollows(const FTileSet& Empty, const FTileSet& Places, const FTileSet& Noticed) const
	{
		constexpr std::ptrdiff_t MostNoticed = 20;
		constexpr std::ptrdiff_t LeastToNoticed = 5;
		constexpr std::ptrdiff_t LeastToOpen = 25;
		FTileSet Hollows(Look.Grid.Count());
		ForAllAreas(Empty - Places, [&](const FArea& Area) {
			const std::ptrdiff_t InSight = std::ranges::count_if(Area, [&Noticed](std::size_t Place) { return Noticed.Has(Place); });
			const bool bOpens = InSight > MostNoticed;
			if ((bOpens && !bFillsAroundNoticed) || std::ssize(Area) < InSight * (bOpens ? LeastToOpen : LeastToNoticed) || !IsBehindWalls(Area, Empty))
			{
				return;
			}
			for (const std::size_t Place : Area)
			{
				if (!bOpens || !Noticed.Has(Place))
				{
					Hollows.Add(Place);
				}
			}
		});
		return Hollows;
	}

	/** Far off in the open sky some levels have writing and the like. A letter stays when the original shows one beside it. */
	void FHiddenWalls::ClearSky(const FTileSet& Hollows, const FTileSet& Seen, FTileSet& Empty)
	{
		constexpr int32 ToNextLetter = 2;
		ForAllAreas(FTileSet::All(Look.Grid.Count()) - Look.Empty, [&](const FArea& Area) {
			std::size_t Sky = FTileGrid::NoPlace;
			bool bKept = false;
			for (const std::size_t Tile : Area)
			{
				ForAllNear(Tile, 1, [&](std::size_t Place) {
					Sky = Look.Empty.Has(Place) ? Place : Sky;
					bKept = bKept || Hollows.Has(Place);
				});
				ForAllNear(Tile, ToNextLetter, [&](std::size_t Place) { bKept = bKept || (Seen.Has(Place) && !Look.Empty.Has(Place)); });
			}
			if (Sky == FTileGrid::NoPlace || bKept)
			{
				return;
			}
			for (const std::size_t Place : Area)
			{
				All[Place] = {FCover::EKind::SkyOf, Sky};
				Empty.Add(Place);
			}
		});
	}

	/**
	 * What stands alone behind the walls goes, and so does a ground's own edge there, where it now goes on: one that the original's view may reach
	 * only where it faces nothing else.
	 */
	FTileSet FHiddenWalls::FindBuried(const FTileSet& Hollows, const FTileSet& Empty, const FTileSet& Seen, const FTileSet& InTheOpen) const
	{
		FTileSet Buried(Look.Grid.Count());
		ForAllAreas(FTileSet::All(Look.Grid.Count()) - Empty, [&](const FArea& Area) {
			const auto IsNearHollow = [&](std::size_t Place) { return IsNear(Place, Hollows); };
			const auto FacesHollow = [&](std::size_t Place) {
				const std::array<std::size_t, 4> Sides = Look.Grid.SidesOf(Place);
				bool bFaces = false;
				for (std::size_t Side = 0; Side < Sides.size(); ++Side)
				{
					bFaces = bFaces || (Sides[Side] != FTileGrid::NoPlace && Hollows.Has(Sides[Side]) && Mason.IsFace(Look.BlockAt[Place], Side));
				}
				return bFaces;
			};
			const bool bAlone = std::ranges::none_of(Area, [&Seen](std::size_t Place) { return Seen.Has(Place); }) && std::ranges::any_of(Area, IsNearHollow);
			for (const std::size_t Place : Area)
			{
				const FBlockLook& Block = Look.At(Place);
				const bool bEdge = Block.bIsGround && (Block.bIsWhole && Block.bIsFilled ? FacesHollow(Place) : IsNearHollow(Place));
				if (bAlone || (bEdge && !(Seen.Has(Place) && IsNear(Place, InTheOpen))))
				{
					Buried.Add(Place);
				}
			}
		});
		return Buried;
	}

	/** From the walls around them inwards. */
	void FHiddenWalls::Fill(const FTileSet& Hollows)
	{
		FTileSet Known(Look.Grid.Count());
		FTileSet Waiting = Hollows;
		FArea Ahead;
		const auto WaitBeside = [&](std::size_t Place) {
			for (const std::size_t Next : Look.Grid.SidesOf(Place))
			{
				if (Next != FTileGrid::NoPlace && Waiting.Has(Next))
				{
					Waiting.Remove(Next);
					Ahead.push_back(Next);
				}
			}
		};
		for (std::size_t Place = 0; Place < Look.Grid.Count(); ++Place)
		{
			if (!Look.Empty.Has(Place) && !Hollows.Has(Place) && !IsCovered(Place))
			{
				Known.Add(Place);
				WaitBeside(Place);
			}
		}
		for (std::size_t Next = 0; Next < Ahead.size(); ++Next)
		{
			const std::size_t Place = Ahead[Next];
			All[Place] = {FCover::EKind::Block, static_cast<std::size_t>(Mason.Choose(BlocksBeside(Place, &Known)))};
			Known.Add(Place);
			WaitBeside(Place);
		}
	}

	/** Corners and the like that belonged to an edge which is gone. */
	void FHiddenWalls::Smooth(const FTileSet& Buried, const FTileSet& InTheOpen)
	{
		const FTileSet Beside = Around(Look.Grid, Buried, 1, 1) - InTheOpen;
		for (std::size_t Place = 0; Place < Look.Grid.Count(); ++Place)
		{
			if (Beside.Has(Place) && !IsCovered(Place))
			{
				const FBlocksBeside Now = BlocksBeside(Place, nullptr);
				if (const int32 Better = Mason.Choose(Now); Mason.Fitting(Better, Now) > Mason.Fitting(Look.BlockAt[Place], Now))
				{
					All[Place] = {FCover::EKind::Block, static_cast<std::size_t>(Better)};
				}
			}
		}
	}

	int32 FHiddenWalls::BlockNow(std::size_t Place) const
	{
		const FCover& Cover = All[Place];
		return Cover.Kind == FCover::EKind::Block ? static_cast<int32>(Cover.Number) : Look.BlockAt[Cover.Kind == FCover::EKind::SkyOf ? Cover.Number : Place];
	}

	/** Of all that is there, or only of what is known by now. */
	FBlocksBeside FHiddenWalls::BlocksBeside(std::size_t Place, const FTileSet* Known) const
	{
		FBlocksBeside Beside{};
		std::ranges::transform(Look.Grid.SidesOf(Place), Beside.begin(), [&](std::size_t Side) {
			return Side == FTileGrid::NoPlace || (Known != nullptr && !Known->Has(Side)) ? UnknownBlock : BlockNow(Side);
		});
		return Beside;
	}
}
