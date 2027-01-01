#include "GuestGround.h"

#include "Jazz1/Play/PlayContext.h"
#include "Jazz1/Play/Objects.h"
#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <numeric>

namespace Carrotus::Guests
{
	namespace
	{
		constexpr int32 TileSize = Jazz2::TileSize;
		constexpr std::size_t GroupsAcross = Jazz1::LevelColumns / 4;
		constexpr std::size_t PlaceCount = std::size_t{Jazz1::LevelColumns} * Jazz1::LevelRows;
		/** Tiles the second game never looks at, being none, have the number 0. */
		constexpr int32 FirstTile = 1;
		/** Level with the ground, whose edges are square in the first game: at home's height they would stop whoever steps off. */
		constexpr int32 RiseOfBridges = 12;
	}

	FGuestGround::FGuestGround(Jazz2::FProgramTables Tables, Jazz2::FAnimationBank Bank, std::shared_ptr<const Jazz2::FFirstJazz> FirstJazz)
	{
		World.FirstJazz = std::move(FirstJazz);
		World.Tables = std::move(Tables);
		World.Bank = std::move(Bank);
		World.Samples = World.Bank.SampleLengths();
		Jazz2::MakeTemplates(World, World.Templates);
		World.SolidRows.resize((FirstTile + Jazz1::BlockCount) * std::size_t{TileSize});
		World.Level.FirstAnimated = Jazz2::TileNumbers;
		World.bHurtsElsewhere = true;
		World.RiseOfBridges = RiseOfBridges;

		Jazz2::FLayer& Layer = World.Level.Layers[Jazz2::PlayLayer];
		Layer.bHasTiles = true;
		Layer.Width = Jazz1::LevelColumns;
		Layer.RepeatedWidth = Jazz1::LevelColumns;
		Layer.Height = Jazz1::LevelRows;
		// Every place has a group of its own, so that each can change alone.
		Layer.Groups.resize(GroupsAcross * Jazz1::LevelRows);
		std::iota(Layer.Groups.begin(), Layer.Groups.end(), uint16{0});
	}

	void FGuestGround::Begin(const Jazz1::FLevel& Level, std::size_t Room)
	{
		State = {};
		State.Events.resize(PlaceCount);
		State.Groups.resize(World.Level.Layers[Jazz2::PlayLayer].Groups.size());
		State.Objects.resize(Room);
		bIsWhole = false;
		for (std::size_t Block = 0; Block < Level.Masks.size(); ++Block)
		{
			MakeSolid(Block, Level.Masks[Block]);
		}
	}

	void FGuestGround::TakeLent(std::span<const uint32> Words, Jazz1::EDifficulty Difficulty)
	{
		World.Difficulty = static_cast<int32>(Difficulty);
		std::ranges::transform(Words, State.Events.begin(), [this](uint32 Word) { return Jazz2::IsLeftOut(Word, World) ? 0 : Word; });
	}

	/** The first game knows cells of four by four pixels only. */
	void FGuestGround::MakeSolid(std::size_t Block, const std::array<uint8, 8>& Cells)
	{
		constexpr int32 CellSize = TileSize / 8;
		const auto First = World.SolidRows.begin() + static_cast<std::ptrdiff_t>((Block + FirstTile) * TileSize);
		for (std::size_t Row = 0; Row < Cells.size(); ++Row)
		{
			uint32 Pixels = 0;
			for (int32 Column = 0; Column < 8; ++Column)
			{
				Pixels |= (Cells[Row] >> Column & 1) != 0 ? 0xfu << Column * CellSize : 0;
			}
			std::fill_n(First + static_cast<std::ptrdiff_t>(Row * CellSize), CellSize, Pixels);
		}
	}

	void FGuestGround::TakeTiles(const Jazz1::FPlayState& Play, int32 FirstX, int32 FirstY, int32 LastX, int32 LastY)
	{
		constexpr uint8 InWall = 0x7a;
		for (int32 TileY = std::max(FirstY, 0); TileY <= std::min(LastY, Jazz1::LevelRows - 1); ++TileY)
		{
			for (int32 TileX = std::max(FirstX, 0); TileX <= std::min(LastX, Jazz1::LevelColumns - 1); ++TileX)
			{
				const uint16 Word = Play.Grid[Jazz1::GridIndex(static_cast<uint32>(TileX), static_cast<uint32>(TileY))];
				const std::size_t Place = static_cast<std::size_t>(TileY) * Jazz1::LevelColumns + static_cast<std::size_t>(TileX);
				State.Groups[Place / 4][Place % 4] = static_cast<uint16>((Word & Jazz1::Tile::BlockMask) + FirstTile);
				uint32& Event = State.Events[Place];
				const bool bIsWayUp = (Word & Jazz1::Tile::EventMask) >> 8 == InWall;
				Event = bIsWayUp ? Jazz2::Event::OneWay : Event == Jazz2::Event::OneWay ? 0 : Event;
			}
		}
	}

	void FGuestGround::Follow(const Jazz1::FPlayWorld& Level, const Jazz1::FPlayState& Play, bool bForShots)
	{
		constexpr int32 Aside = 4;
		constexpr int32 Above = 3;
		constexpr int32 Below = 5;
		constexpr int32 DeepestWater = 0x7ff;
		for (std::size_t Slot = 0; Slot < Play.BreakingMasks.size(); ++Slot)
		{
			MakeSolid(Jazz1::FirstBreakingBlock + Slot, Play.BreakingMasks[Slot]);
		}
		const int32 MiddleX = Play.Player.X / TileSize;
		const int32 MiddleY = Play.Player.Y / TileSize;
		if (bForShots && !bIsWhole)
		{
			bIsWhole = true;
			TakeTiles(Play, 0, 0, Jazz1::LevelColumns - 1, Jazz1::LevelRows - 1);
		}
		// Wherever the player stands in the view, no more than one of it lies to either side.
		const int32 InSightX = bForShots ? Level.AwakeWidth / TileSize + 1 : 0;
		const int32 InSightY = bForShots ? (Level.AwakeHeight + Level.AwakeBelow) / TileSize + 1 : 0;
		TakeTiles(Play, MiddleX - std::max(Aside, InSightX), MiddleY - std::max(Above, InSightY), MiddleX + std::max(Aside, InSightX), MiddleY + std::max(Below, InSightY));
		State.WaterLevel = Play.WaterY > DeepestWater ? Jazz2::FPlayState::NoWater : Play.WaterY * Jazz2::Pixel;
		World.Endless = Level.Endless;
		World.ViewWidth = Level.ViewWidth;
		World.AwakeWidth = std::max(Level.ViewWidth, Jazz2::FPlayWorld::UsualWidth);
	}
}
