#include "Jazz2/Picture/FrontWalls.h"

#include "Jazz2/Picture/LevelTiles.h"
#include "Jazz2/Play/StepContext.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Whether each cell of a layer is seen right before the one of the same place that things live in. */
		bool LiesOverPlay(const FLayer& Layer)
		{
			constexpr uint32 Elsewhere = FLayer::RepeatsX | FLayer::RepeatsY | FLayer::LimitsView | FLayer::Textured;
			return Layer.bHasTiles && Layer.SpeedX == Pixel && Layer.SpeedY == Pixel && Layer.OwnSpeedX == 0 && Layer.OwnSpeedY == 0 && (Layer.Flags & Elsewhere) == 0;
		}

		int32 Signed(uint32 Word, int32 Shift)
		{
			constexpr int32 Bits = 7;
			const int32 Value = static_cast<int32>(Word >> (EventWord::ParameterShift + Shift) & ((1u << Bits) - 1));
			return Value - ((Value >> (Bits - 1)) << Bits);
		}

		/** The tiles that show a pipe: all that is painted on the way from where a rabbit is shot to where it slows down or turns. */
		FTileSet FindPipes(const FPlayWorld& World, const FTileGrid& Grid, const FTileSet& Painted)
		{
			constexpr int32 ShotSteps = 35;
			FTileSet Pipes(Grid.Count());
			for (int32 Row = 0; Row < Grid.Rows; ++Row)
			{
				for (int32 Column = 0; Column < Grid.Columns; ++Column)
				{
					const uint32 Word = World.Level.Events[static_cast<std::size_t>(Row * Grid.Columns + Column)];
					if ((Word & EventWord::NumberMask) != static_cast<uint32>(Event::Tube))
					{
						continue;
					}
					int32 X = Column * TileSize + TileSize / 2;
					int32 Y = Row * TileSize + TileSize / 2;
					for (int32 Step = 0; Step <= ShotSteps && X >= 0 && Y >= 0 && X / TileSize < Grid.Columns && Y / TileSize < Grid.Rows; ++Step)
					{
						const std::size_t Place = Grid.PlaceOf(X / TileSize, Y / TileSize);
						if (!Painted.Has(Place))
						{
							break;
						}
						Pipes.Add(Place);
						X += Signed(Word, 0);
						Y += Signed(Word, 7);
					}
				}
			}
			return Pipes;
		}
	}

	FFrontWalls::FFrontWalls(const FPlayWorld& World) : Columns(World.TileColumns()), Rows(World.TileRows())
	{
		const FLevelTiles Tiles(World);
		const FTileGrid& Grid = Tiles.Size();
		const FTileSet Reached = Tiles.FindPlaces();
		Walls.fill(FTileSet(Grid.Count()));
		for (std::size_t Index = 0; Index < static_cast<std::size_t>(PlayLayer); ++Index)
		{
			const FLayer& Layer = World.Level.Layers[Index];
			if (!LiesOverPlay(Layer))
			{
				continue;
			}
			FTileSet Painted(Grid.Count());
			FTileSet Filled(Grid.Count());
			for (int32 CellX = 0; CellX < std::min(Layer.Width, Columns); ++CellX)
			{
				for (int32 CellY = 0; CellY < std::min(Layer.Height, Rows); ++CellY)
				{
					const FBlockLook Look = Tiles.LookAt(TileWordIn(World.Level, Layer, CellX, CellY));
					const std::size_t Place = Grid.PlaceOf(CellX, CellY);
					if (!Look.bIsBlank)
					{
						Painted.Add(Place);
					}
					if (Look.bIsFilled)
					{
						Filled.Add(Place);
					}
				}
			}
			const FTileSet Pipes = FindPipes(World, Grid, Painted);
			const auto CanOpen = [&](std::size_t Place) {
				return Reached.Has(Place) && !Pipes.Has(Place) && !std::ranges::all_of(Tiles.SolidAt(Place), [](uint8 Row) { return Row == 0xff; });
			};
			for (std::size_t Place = 0; Place < Grid.Count(); ++Place)
			{
				const std::array<std::size_t, 4> Sides = Grid.SidesOf(Place);
				const auto IsWall = [&](std::size_t At) { return At != FTileGrid::NoPlace && Filled.Has(At) && CanOpen(At); };
				if (Painted.Has(Place) && CanOpen(Place) && (IsWall(Place) || std::ranges::any_of(Sides, IsWall)))
				{
					Walls[Index].Add(Place);
				}
			}
		}
	}
}
