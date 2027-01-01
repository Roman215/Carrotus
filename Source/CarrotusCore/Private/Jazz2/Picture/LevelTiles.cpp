#include "Jazz2/Picture/LevelTiles.h"

#include "Jazz2/Play/StepContext.h"
#include "Jazz2/Play/Things.h"

#include <algorithm>
#include <bit>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 PixelsPerTile = TileSize * TileSize;

		int32 CountOf(const FTile::FBits& Bits)
		{
			int32 Count = 0;
			for (const uint32 Row : Bits)
			{
				Count += std::popcount(Row);
			}
			return Count;
		}

		bool LetsThrough(int32 Number)
		{
			return Number == Event::OneWay || Number == Event::Vine || Number == Event::Hook || Number == Event::HPole || Number == Event::VPole || Number == Event::Tube ||
				(Number >= Thing::ShotScenery && Number <= Thing::StompScenery) || Number == Thing::TriggerScenery;
		}
	}

	uint16 TileWordIn(const FLevelFile& Level, const FLayer& Layer, int32 CellX, int32 CellY)
	{
		const uint16 Group = Layer.Groups[static_cast<std::size_t>(CellY * Layer.GroupsAcross() + CellX / 4)];
		return Level.Groups[Group][static_cast<std::size_t>(CellX % 4)] & (TileWord::NumberMask | TileWord::Flipped);
	}

	FLevelTiles::FLevelTiles(const FPlayWorld& InWorld) : World(InWorld), Grid{InWorld.TileColumns(), InWorld.TileRows()}, Words(Grid.Count())
	{
		for (std::size_t Place = 0; Place < Words.size(); ++Place)
		{
			Words[Place] = TileWordIn(World.Level, World.Level.Layers[PlayLayer], Grid.ColumnOf(Place), Grid.RowOf(Place));
		}
		Met = Words;
		std::ranges::sort(Met);
		const auto Same = std::ranges::unique(Met);
		Met.erase(Same.begin(), Same.end());
	}

	FLevelLook FLevelTiles::Look() const
	{
		std::vector<FBlockLook> Looks;
		std::ranges::transform(Met, std::back_inserter(Looks), [this](uint16 Word) { return LookAt(Word); });
		FLevelLook All(Grid, std::move(Looks));
		for (std::size_t Place = 0; Place < Words.size(); ++Place)
		{
			All.Put(Place, static_cast<std::size_t>(std::ranges::lower_bound(Met, Words[Place]) - Met.begin()));
		}
		return All;
	}

	FBlockLook FLevelTiles::LookAt(uint16 Word) const
	{
		constexpr int32 MostSpeck = PixelsPerTile / 32;
		const uint16 Number = NumberOf(Word);
		const FTile& Tile = World.Tileset.Tiles[Number];
		const int32 Shown = Number == 0 ? 0 : CountOf(Tile.Shown);
		const int32 Solid = Number == 0 ? 0 : CountOf(Tile.Solid);
		const bool bIsPlain = World.Level.TileKinds[Number] == static_cast<uint8>(ETileKind::Plain);
		return {.bIsBlank = Shown == 0, .bIsFilled = bIsPlain && Shown >= PixelsPerTile - MostSpeck, .bIsGround = Solid != 0, .bIsWhole = Solid == PixelsPerTile,
			.bCanBuild = (Word & TileWord::NumberMask) < World.Level.FirstAnimated};
	}

	FBodyWalk::FSolidCells FLevelTiles::SolidAt(std::size_t Place) const
	{
		FBodyWalk::FSolidCells Cells{};
		const uint16 Number = NumberOf(Words[Place]);
		if (Number == 0 || LetsThrough(EventAt(Place)))
		{
			return Cells;
		}
		const FTile::FBits& Solid = World.Tileset.Tiles[Number].Solid;
		constexpr int32 Wide = FBodyWalk::PixelsPerCell;
		for (int32 Cell = 0; Cell < FBodyWalk::CellsPerTile * FBodyWalk::CellsPerTile; ++Cell)
		{
			const int32 Column = Cell % FBodyWalk::CellsPerTile;
			const int32 Row = Cell / FBodyWalk::CellsPerTile;
			int32 Pixels = 0;
			for (int32 Line = 0; Line < Wide; ++Line)
			{
				Pixels += std::popcount(Solid[static_cast<std::size_t>(Row * Wide + Line)] >> Column * Wide & ((1u << Wide) - 1));
			}
			const int32 Shown = (Words[Place] & TileWord::Flipped) != 0 ? FBodyWalk::CellsPerTile - 1 - Column : Column;
			Cells[static_cast<std::size_t>(Row)] |= Pixels * 2 > Wide * Wide ? static_cast<uint8>(1 << Shown) : uint8{0};
		}
		return Cells;
	}

	int32 FLevelTiles::EventAt(std::size_t Place) const
	{
		return static_cast<int32>(World.Level.Events[static_cast<std::size_t>(Grid.RowOf(Place) * Grid.Columns + Grid.ColumnOf(Place))] & EventWord::NumberMask);
	}

	/** The tile itself, or what an animated one begins with. */
	uint16 FLevelTiles::NumberOf(uint16 Word) const
	{
		const int32 Number = Word & TileWord::NumberMask;
		const int32 Animated = Number - World.Level.FirstAnimated;
		if (Animated < 0)
		{
			return static_cast<uint16>(Number);
		}
		const uint16 First = static_cast<std::size_t>(Animated) < World.Level.AnimatedTiles.size() ? World.Level.AnimatedTiles[static_cast<std::size_t>(Animated)].Frames[0] : uint16{0};
		return (First & TileWord::NumberMask) < World.Level.FirstAnimated ? static_cast<uint16>(First & TileWord::NumberMask) : uint16{0};
	}

	FTileSet FLevelTiles::FindPlaces() const
	{
		FBodyWalk Walk(Grid, [this](std::size_t Place) { return SolidAt(Place); });
		FTileSet Places(Grid.Count());
		FTileSet Things(Grid.Count());
		for (std::size_t Place = 0; Place < Grid.Count(); ++Place)
		{
			const int32 Number = EventAt(Place);
			if (Number == 0)
			{
				continue;
			}
			Things.Add(Place);
			if ((Number >= Event::JazzStart && Number <= Event::VersusStart) || Number == Event::WarpTarget)
			{
				constexpr int32 Cells = FBodyWalk::CellsPerTile;
				Places |= Walk.From((Grid.ColumnOf(Place) - 1) * Cells, (Grid.RowOf(Place) - 1) * Cells, 3 * Cells, 3 * Cells);
			}
		}
		return Places | Walk.PlacesWith(Things);
	}
}
