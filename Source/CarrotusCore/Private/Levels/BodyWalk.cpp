#include "Levels/BodyWalk.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		/** A crouching body in cells. */
		constexpr int32 BodyColumns = 3;
		constexpr int32 BodyRows = 5;

		FBits& RowIn(std::vector<FBits>& Rows, int32 Row) { return Rows[static_cast<std::size_t>(Row)]; }
	}

	FBodyWalk::FBodyWalk(const FTileGrid& InGrid, const std::function<FSolidCells(std::size_t Place)>& SolidAt)
		: Grid(InGrid)
		, CellColumns(InGrid.Columns * CellsPerTile)
		, CellRows(InGrid.Rows * CellsPerTile)
		, Blocked(static_cast<std::size_t>(CellRows), FBits(static_cast<std::size_t>(CellColumns)))
	{
		for (std::size_t Place = 0; Place < Grid.Count(); ++Place)
		{
			const FSolidCells Solid = SolidAt(Place);
			for (int32 Row = 0; Row < CellsPerTile; ++Row)
			{
				for (int32 Column = 0; Column < CellsPerTile; ++Column)
				{
					if ((Solid[static_cast<std::size_t>(Row)] >> Column & 1) != 0)
					{
						RowIn(Blocked, Grid.RowOf(Place) * CellsPerTile + Row).Add(static_cast<std::size_t>(Grid.ColumnOf(Place) * CellsPerTile + Column));
					}
				}
			}
		}
		// A body is where its upper left cell is: ground anywhere to the right of that or below it is in its way.
		for (int32 Row = 0; Row < CellRows; ++Row)
		{
			for (int32 Below = Row + 1; Below < std::min(Row + BodyRows, CellRows); ++Below)
			{
				RowIn(Blocked, Row) |= RowIn(Blocked, Below);
			}
			for (int32 Beside = 1; Beside < BodyColumns; ++Beside)
			{
				RowIn(Blocked, Row).SpreadDown();
			}
		}
	}

	FTileSet FBodyWalk::From(int32 Column, int32 Row, int32 Columns, int32 Rows)
	{
		FTileSet Tiles(Grid.Count());
		for (int32 Y = std::max(Row, 0); Y < std::min(Row + Rows, CellRows); ++Y)
		{
			ReachRuns(Y, std::max(Column, 0), std::min(Column + Columns, CellColumns) - 1, Tiles);
		}
		while (!Ahead.empty())
		{
			const FRun Run = Ahead.back();
			Ahead.pop_back();
			for (const int32 Y : {Run.Row - 1, Run.Row + 1})
			{
				if (Y >= 0 && Y < CellRows)
				{
					ReachRuns(Y, Run.First, Run.Last, Tiles);
				}
			}
		}
		return Tiles;
	}

	FTileSet FBodyWalk::PlacesWith(const FTileSet& Things)
	{
		constexpr std::size_t MostTilesToThing = 50;
		FTileSet Places(Grid.Count());
		for (std::size_t Place = 0; Place < Grid.Count(); ++Place)
		{
			const int32 Column = Grid.ColumnOf(Place) * CellsPerTile;
			const int32 Row = Grid.RowOf(Place) * CellsPerTile;
			if (!Things.Has(Place) || !IsAnyFree(Column, Row))
			{
				continue;
			}
			const FTileSet Space = From(Column, Row, CellsPerTile, CellsPerTile);
			if (Space.Count() <= (Space & Things).Count() * MostTilesToThing)
			{
				Places |= Space;
			}
		}
		return Places;
	}

	bool FBodyWalk::IsAnyFree(int32 Column, int32 Row)
	{
		for (int32 Cell = 0; Cell < CellsPerTile * CellsPerTile; ++Cell)
		{
			if (!RowIn(Blocked, Row + Cell / CellsPerTile).Has(static_cast<std::size_t>(Column + Cell % CellsPerTile)))
			{
				return true;
			}
		}
		return false;
	}

	void FBodyWalk::ReachRuns(int32 Row, int32 From, int32 To, FTileSet& Tiles)
	{
		FBits& Cells = RowIn(Blocked, Row);
		const auto IsFree = [&](int32 Column) { return Column >= 0 && Column < CellColumns && !Cells.Has(static_cast<std::size_t>(Column)); };
		for (int32 Column = From; Column <= To; ++Column)
		{
			if (!IsFree(Column))
			{
				continue;
			}
			FRun Run{Row, Column, Column};
			while (IsFree(Run.First - 1))
			{
				--Run.First;
			}
			while (IsFree(Run.Last + 1))
			{
				++Run.Last;
			}
			for (int32 Cell = Run.First; Cell <= Run.Last; ++Cell)
			{
				Cells.Add(static_cast<std::size_t>(Cell));
			}
			for (int32 TileX = Run.First / CellsPerTile; TileX <= (std::min(Run.Last + BodyColumns, CellColumns) - 1) / CellsPerTile; ++TileX)
			{
				Tiles.Add(Grid.PlaceOf(TileX, Row / CellsPerTile));
				Tiles.Add(Grid.PlaceOf(TileX, (std::min(Row + BodyRows, CellRows) - 1) / CellsPerTile));
			}
			Ahead.push_back(Run);
			Column = Run.Last;
		}
	}
}
