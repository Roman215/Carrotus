#include "Editor/Drawing.h"
#include "Episodes/FirstLevel.h"
#include "Jazz1/Formats/Blocks.h"
#include "Jazz1/Formats/Sprites.h"

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz1::FLevel;
		namespace Tile = Jazz1::Tile;

		constexpr uint16 LookMask = Tile::BlockMask | Tile::DarkSky;
		constexpr int32 EventShift = 8;
		constexpr int32 ColumnsPerTile = Jazz1::FBlocks::Size / Jazz1::PixelsPerColumn;

		/** The level has its tiles by column. */
		std::size_t InLevel(std::size_t Place)
		{
			return Place % Jazz1::LevelColumns * Jazz1::LevelRows + Place / Jazz1::LevelColumns;
		}
	}

	FDrawing Draw(const FLevel& Level, const Episodes::FLevelHead& Head)
	{
		FDrawing Drawing;
		FTileLayer& Layer = Drawing.Layers.emplace_back();
		Layer.Width = Jazz1::LevelColumns;
		Layer.Across = Jazz1::LevelColumns;
		Layer.Height = Jazz1::LevelRows;
		Layer.Tiles.resize(Level.Grid.size());
		Drawing.Things.resize(Level.Grid.size());
		for (std::size_t Place = 0; Place < Level.Grid.size(); ++Place)
		{
			const uint16 Word = Level.Grid[InLevel(Place)];
			Layer.Tiles[Place] = Word & LookMask;
			Drawing.Things[Place] = (Word & Tile::EventMask) >> EventShift;
		}
		FLevelSettings& Settings = Drawing.Settings;
		Settings.Head = Head;
		Settings.Music = Level.Music;
		Settings.Start = FCell{Level.StartColumn / ColumnsPerTile, Level.StartY / Jazz1::FBlocks::Size};
		Settings.Water = Level.WaterY < Episodes::DryLevel ? std::optional<int32>(Level.WaterY) : std::nullopt;
		return Drawing;
	}

	void PutInto(FLevel& Level, const FDrawing& Drawing)
	{
		for (std::size_t Place = 0; Place < Level.Grid.size(); ++Place)
		{
			const uint32 Thing = Drawing.Things[Place] < Episodes::FirstBroughtThing ? Drawing.Things[Place] : 0;
			Level.Grid[InLevel(Place)] = static_cast<uint16>((Drawing.PlayLayer().Tiles[Place] & LookMask) | (Thing << EventShift & Tile::EventMask));
		}
		const FLevelSettings& Settings = Drawing.Settings;
		Level.Music = Settings.Music;
		if (const FCell Was{Level.StartColumn / ColumnsPerTile, Level.StartY / Jazz1::FBlocks::Size}; Settings.Start && *Settings.Start != Was)
		{
			Level.StartColumn = static_cast<int16>(Settings.Start->X * ColumnsPerTile);
			Level.StartY = static_cast<int16>(Settings.Start->Y * Jazz1::FBlocks::Size);
		}
		Level.WaterY = static_cast<int16>(Settings.Water.value_or(Episodes::DryLevel));
	}
}
