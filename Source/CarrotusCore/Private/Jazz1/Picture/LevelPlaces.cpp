#include "Jazz1/Picture/LevelPlaces.h"

#include "Jazz1/Play/Objects.h"
#include "Levels/BodyWalk.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 InWall = 0x7a;

		uint8 EventOf(const FLevel& Level, std::size_t Place)
		{
			return static_cast<uint8>((Level.Grid[Place] & Tile::EventMask) >> 8);
		}

		/** Whether a tile's event opens its ground: one can be in it, or break it. */
		bool LetsThrough(const FLevel& Level, uint8 Number)
		{
			return Number == InWall || (Number != 0 && Number < InWall && Level.Events[Number].Behaviour == ObjectBehaviour::BreakingBlock);
		}
	}

	FTileSet FindPlaces(const FLevel& Level)
	{
		// The start and a warp put the player somewhere near, from where they fall or are pushed out of the ground.
		constexpr int32 CellsBefore = 4;
		constexpr int32 CellsAcross = 16;
		constexpr int32 CellsDown = 10;
		FBodyWalk Walk(LevelGrid, [&Level](std::size_t Place) {
			return LetsThrough(Level, EventOf(Level, Place)) ? FBodyWalk::FSolidCells{} : Level.Masks[Level.Grid[Place] & Tile::BlockMask];
		});
		FTileSet Places = Walk.From(Level.StartColumn - CellsBefore, Level.StartY / FBodyWalk::PixelsPerCell, CellsAcross, CellsDown);
		FTileSet Things(LevelGrid.Count());
		for (std::size_t Place = 0; Place < LevelGrid.Count(); ++Place)
		{
			const uint8 Number = EventOf(Level, Place);
			if (Number == 0)
			{
				continue;
			}
			Things.Add(Place);
			if (const FEvent& Event = Level.Events[Number]; Number < InWall && Event.Kind == ObjectKind::Warp)
			{
				Places |= Walk.From(Event.A * FBodyWalk::CellsPerTile - CellsBefore, Event.B * FBodyWalk::CellsPerTile, CellsAcross, CellsDown);
			}
		}
		return Places | Walk.PlacesWith(Things);
	}
}
