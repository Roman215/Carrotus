#include "Editor/FirstKit.h"

#include "Editor/Brush.h"
#include "Editor/FirstSky.h"
#include "Editor/FirstStage.h"
#include "Editor/FirstThings.h"
#include "Episodes/FirstLevel.h"
#include "Jazz1/Picture/PlayImages.h"
#include "Jazz1/Picture/Shades.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz1::FBlocks;
		using Jazz1::FPlayWorld;

		constexpr int32 CellSize = 4;

		FKitTile TileOfBlock(const FBlocks& Blocks, const std::array<uint8, 8>& Mask, int32 Number)
		{
			const std::span<const uint8> Pixels = Blocks.Block(Number);
			FKitTile Tile;
			Tile.Picture = {.Width = FKitTile::Size, .Height = FKitTile::Size, .Pixels = {Pixels.begin(), Pixels.end()}, .Clear = FBlocks::SkyPixel};
			Tile.bIsBlank = std::ranges::all_of(Pixels, [](uint8 Pixel) { return Pixel == FBlocks::SkyPixel; });
			for (int32 Row = 0; Row < FKitTile::Size; ++Row)
			{
				for (int32 Column = 0; Column < FKitTile::Size; ++Column)
				{
					const bool bIsSolid = (Mask[static_cast<std::size_t>(Row / CellSize)] >> Column / CellSize & 1) != 0;
					Tile.Solid[static_cast<std::size_t>(Row)] |= uint32{bIsSolid} << Column;
				}
			}
			return Tile;
		}

		FThingKind StartOfLevel()
		{
			FThingKind Start;
			Start.Number = StartThing;
			Start.Name = "Level Start";
			Start.Group = EThingGroup::Signs;
			Start.Label = {"Start", ""};
			return Start;
		}
	}

	TResult<FKit> MakeKit(const FFirstStock& Stock, const Jazz1::FLevel& Level, Episodes::FFirstPlace Model)
	{
		TResult<FPlayWorld> World = Jazz1::LoadPlayWorld(Stock.Folder, Stock.Tables, Level, Model.World, Model.Level);
		if (!World)
		{
			return World.Error();
		}
		const TResult<Jazz1::FPlayArt> Art = Jazz1::LoadPlayArt(Stock.Folder, World.Value());
		if (!Art)
		{
			return Art.Error();
		}
		FKit Kit;
		Kit.Game = EGame::Jazz1;
		Kit.Painted = FBlocks::Count;
		Kit.FirstAnimated = FBlocks::Count;
		for (int32 Number = 0; Number < FBlocks::Count; ++Number)
		{
			Kit.Tiles.push_back(TileOfBlock(Art.Value().Blocks, Level.Masks[static_cast<std::size_t>(Number)], Number));
		}
		Kit.Things = NameThings(Level);
		FFirstStage Stage(Stock.Tables, World.Value(), Art.Value());
		for (FThingKind& Thing : Kit.Things)
		{
			Thing.Picture = Stage.Look(Thing.Number);
			Kit.Colours = Stage.Colours();
		}
		Kit.Things.insert(std::ranges::find(Kit.Things, EThingGroup::Signs, &FThingKind::Group), StartOfLevel());
		Kit.Air = Episodes::AirOf(Level);
		Kit.Sky = SkyOf(Level, Art.Value().Blocks);
		if (Level.Background == 1 || Level.Background == Jazz1::ManySkies || Level.HasWater())
		{
			constexpr uint8 DarkSky = 0x1f;
			Kit.DarkSky = DarkSky;
		}
		Kit.SortThings();
		return Kit;
	}
}
