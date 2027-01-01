#include "Episodes/FirstLevel.h"

#include "CellWords.h"
#include "EventWords.h"
#include "Episodes/ThingSource.h"
#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz1/Play/ThingsLeft.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>
#include <array>
#include <utility>

namespace Carrotus::Episodes
{
	namespace
	{
		using Jazz1::FLevel;
		namespace Tile = Jazz1::Tile;

		constexpr std::string_view TilesSection = "tiles";
		constexpr std::string_view EventsSection = "events";
		constexpr std::string_view MusicLine = "music";
		constexpr std::string_view StartLine = "start";
		constexpr std::string_view WaterLine = "water";
		constexpr std::string_view NoWater = "none";
		constexpr int32 EventShift = 8;
		constexpr char DarkSky = '!';

		using FCells = std::vector<uint32>;

		/** Of every tile some bits, row by row; the level has them by column. */
		FCells CellsOf(const FLevel& Level, uint16 Mask, int32 Shift)
		{
			FCells Cells(Level.Grid.size());
			for (std::size_t Place = 0; Place < Cells.size(); ++Place)
			{
				const std::size_t Column = Place % Jazz1::LevelColumns;
				const std::size_t Row = Place / Jazz1::LevelColumns;
				Cells[Place] = static_cast<uint32>((Level.Grid[Column * Jazz1::LevelRows + Row] & Mask) >> Shift);
			}
			return Cells;
		}

		void SetCells(FLevel& Level, const FCells& Cells, uint16 Mask, int32 Shift)
		{
			for (std::size_t Place = 0; Place < Cells.size(); ++Place)
			{
				const std::size_t Column = Place % Jazz1::LevelColumns;
				const std::size_t Row = Place / Jazz1::LevelColumns;
				uint16& Word = Level.Grid[Column * Jazz1::LevelRows + Row];
				Word = static_cast<uint16>((Word & ~Mask) | (Cells[Place] << Shift & Mask));
			}
		}

		constexpr uint16 LookMask = Tile::BlockMask | Tile::DarkSky;

		/** `12`, or `12!` where the sky behind it is the other one. */
		FCellWords TileWords()
		{
			return {[](uint32 Cell) { return std::to_string(Cell & Tile::BlockMask) + ((Cell & Tile::DarkSky) != 0 ? std::string(1, DarkSky) : std::string()); },
				[](std::string_view Text) -> std::optional<uint32> {
					const bool bIsDark = Text.ends_with(DarkSky);
					Text.remove_suffix(bIsDark ? 1 : 0);
					const std::optional<uint32> Block = NumberUpTo(Text, Tile::BlockMask);
					return Block ? std::optional(*Block | (bIsDark ? Tile::DarkSky : 0u)) : std::nullopt;
				}};
		}

		std::string StartOf(const FLevel& Level)
		{
			return PairText(Level.StartColumn / (Jazz1::FBlocks::Size / Jazz1::PixelsPerColumn), Level.StartY / Jazz1::FBlocks::Size);
		}
	}

	uint16 AirOf(const FLevel& Level)
	{
		std::array<int32, Jazz1::BlockCount> Often{};
		for (const uint16 Word : Level.Grid)
		{
			const std::size_t Block = Word & Tile::BlockMask;
			Often[Block] += std::ranges::all_of(Level.Masks[Block], [](uint8 Row) { return Row == 0; }) ? 1 : 0;
		}
		return static_cast<uint16>(std::ranges::max_element(Often) - Often.begin());
	}

	FLevel WithoutCells(const FLevel& Model)
	{
		constexpr int32 FirstFreeColumn = 2;
		constexpr int32 FirstFreeRow = 2;
		FLevel Level = Model;
		Level.Grid.fill(AirOf(Model));
		Level.StartColumn = FirstFreeColumn * (Jazz1::FBlocks::Size / Jazz1::PixelsPerColumn);
		Level.StartY = FirstFreeRow * Jazz1::FBlocks::Size;
		Level.WaterY = DryLevel;
		CountThings(Level);
		return Level;
	}

	FLevel LayOver(const FLevelText& Text, FLevel Beginning, int32& Unread, FBroughtCells* Brought)
	{
		FLevel Level = std::move(Beginning);
		FCells Tiles = CellsOf(Level, LookMask, 0);
		FCells Events = CellsOf(Level, Tile::EventMask, EventShift);
		const std::string_view TileLines = Text.Section(TilesSection);
		const std::string_view EventLines = Text.Section(EventsSection);
		Unread = ReadCells(TileLines, Jazz1::LevelColumns, Tiles, TileWords()) + ReadCells(EventLines, Jazz1::LevelColumns, Events, FirstEventWords());
		for (std::size_t Place = 0; Place < Events.size(); ++Place)
		{
			if (Events[Place] < FirstBroughtThing)
			{
				continue;
			}
			if (const uint32 Thing = std::exchange(Events[Place], 0); Brought != nullptr)
			{
				Brought->emplace(Place, Thing);
			}
		}
		SetCells(Level, Tiles, LookMask, 0);
		SetCells(Level, Events, Tile::EventMask, EventShift);
		Level.Music = Text.Word(MusicLine).value_or(Level.Music);
		if (const std::optional<FPair> Start = PairIn(Text.Word(StartLine).value_or(std::string())))
		{
			Level.StartColumn = static_cast<int16>(std::clamp(Start->X, 0, Jazz1::LevelColumns - 1) * (Jazz1::FBlocks::Size / Jazz1::PixelsPerColumn));
			Level.StartY = static_cast<int16>(std::clamp(Start->Y, 0, Jazz1::LevelRows - 1) * Jazz1::FBlocks::Size);
		}
		if (const std::optional<std::string> Water = Text.Word(WaterLine))
		{
			const std::optional<uint32> Y = NumberUpTo(*Water, DryLevel);
			Level.WaterY = Y ? static_cast<int16>(*Y) : *Water == NoWater ? DryLevel : Level.WaterY;
		}
		if (!EventLines.empty())
		{
			CountThings(Level);
		}
		return Level;
	}

	void PutInto(FLevelText& Text, const FLevel& Level, const FLevel& Beginning, const FBroughtCells& Brought)
	{
		FCells Events = CellsOf(Level, Tile::EventMask, EventShift);
		for (const auto& [Place, Thing] : Brought)
		{
			Events[Place] = Thing;
		}
		const auto SetChanged = [&Text](std::string_view Name, const std::string& Is, const std::string& Was) { Is == Was ? Text.DropWord(Name) : Text.SetWord(Name, Is); };
		const auto WaterOf = [](const FLevel& Of) { return Of.WaterY == DryLevel ? std::string(NoWater) : std::to_string(Of.WaterY); };
		SetChanged(MusicLine, Level.Music, Beginning.Music);
		SetChanged(StartLine, StartOf(Level), StartOf(Beginning));
		SetChanged(WaterLine, WaterOf(Level), WaterOf(Beginning));
		Text.SetSection(TilesSection, WriteCells(Jazz1::LevelColumns, CellsOf(Beginning, LookMask, 0), CellsOf(Level, LookMask, 0), TileWords()));
		Text.SetSection(EventsSection,
			WriteCells(Jazz1::LevelColumns, CellsOf(Beginning, Tile::EventMask, EventShift), Events, FirstEventWords()));
	}

	void CountThings(FLevel& Level)
	{
		constexpr std::array Difficulties{Jazz1::EDifficulty::Easy, Jazz1::EDifficulty::Medium, Jazz1::EDifficulty::Hard};
		Level.Enemies.fill(0);
		Level.Items = 0;
		std::array<bool, Difficulties.size()> HasBoss{};
		for (const uint16 Word : Level.Grid)
		{
			const std::size_t Number = static_cast<std::size_t>(Word & Tile::EventMask) >> EventShift;
			const Jazz1::FEvent& Event = Level.Events[Number];
			const bool bIsBoss = Jazz1::IsBoss(Event);
			if (Number == 0 || (!bIsBoss && !Jazz1::IsCounted(Event)))
			{
				continue;
			}
			if (Event.Kind == Jazz1::ObjectKind::Item)
			{
				++Level.Items;
				continue;
			}
			for (std::size_t Difficulty = 0; Difficulty < Difficulties.size(); ++Difficulty)
			{
				const bool bIsThere = Jazz1::IsThere(Difficulties[Difficulty], Event);
				// However many there are, the level is over with the first.
				const bool bCounts = bIsThere && !(bIsBoss && HasBoss[Difficulty]);
				HasBoss[Difficulty] = HasBoss[Difficulty] || (bIsThere && bIsBoss);
				Level.Enemies[Difficulty] = static_cast<int16>(Level.Enemies[Difficulty] + (bCounts ? 1 : 0));
			}
		}
	}
}
