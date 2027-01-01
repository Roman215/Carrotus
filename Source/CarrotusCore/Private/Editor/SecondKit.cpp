#include "Editor/SecondKit.h"

#include "Editor/SecondStage.h"
#include "Editor/SecondThings.h"
#include "Editor/ThingSketch.h"
#include "Jazz2/Shell/GameFiles.h"

#include <algorithm>
#include <memory>

namespace Carrotus::Editor
{
	namespace
	{
		using Jazz2::FLevelFile;
		using Jazz2::FTile;

		/** What the game's own level editor calls everything by. */
		constexpr std::string_view ThingListFile = "JCS.ini";

		FKitTile TileOf(const FTile& Tile)
		{
			std::array<int16, FKitTile::Size * FKitTile::Size> Pixels{};
			bool bIsWhole = true;
			for (std::size_t Place = 0; Place < Pixels.size(); ++Place)
			{
				const bool bIsSeen = (Tile.Shown[Place / FKitTile::Size] >> Place % FKitTile::Size & 1) != 0;
				bIsWhole = bIsWhole && bIsSeen;
				Pixels[Place] = bIsSeen ? Tile.Pixels[Place] : int16{-1};
			}
			FKitTile Made;
			Made.Solid = Tile.Solid;
			if (bIsWhole)
			{
				Made.Picture = {.Width = FKitTile::Size, .Height = FKitTile::Size, .Pixels = {Tile.Pixels.begin(), Tile.Pixels.end()}};
				return Made;
			}
			// Its edges stay, so that all tiles are of one size.
			FKitPicture Cut = MakeKitPicture(Pixels, FKitTile::Size, 0, 0);
			const uint8 Clear = Cut.Clear.value_or(0);
			Made.bIsBlank = !Cut.IsThere();
			std::array<bool, 256> Used{};
			std::ranges::for_each(Pixels, [&Used](int16 Pixel) { Used[static_cast<std::size_t>(std::max<int16>(Pixel, 0))] |= Pixel >= 0; });
			const auto Free = std::ranges::find(Used, false);
			const auto Nothing = static_cast<uint8>(Free != Used.end() ? Free - Used.begin() : Clear);
			Made.Picture = {.Width = FKitTile::Size, .Height = FKitTile::Size, .Clear = Nothing};
			std::ranges::transform(Pixels, std::back_inserter(Made.Picture.Pixels), [Nothing](int16 Pixel) { return Pixel < 0 ? Nothing : static_cast<uint8>(Pixel); });
			return Made;
		}
	}

	std::vector<FThingKind> ReadThings(const Jazz2::FGameFiles& Stock)
	{
		const TResult<std::vector<uint8>> List = Stock.Folder.Read(ThingListFile);
		return ReadThingList(List ? std::string_view(reinterpret_cast<const char*>(List.Value().data()), List.Value().size()) : std::string_view());
	}

	TResult<FKit> MakeKit(const Jazz2::FGameFiles& Stock, const FLevelFile& Level)
	{
		FKit Kit;
		Kit.Game = EGame::Jazz2;
		Kit.Things = ReadThings(Stock);
		const TResult<std::unique_ptr<FSecondStage>> Stage = FSecondStage::Open(Stock, Level, Kit.Things);
		if (!Stage)
		{
			return Stage.Error();
		}
		const Jazz2::FTileset& Tileset = Stage.Value()->Tileset();
		Kit.Colours = Tileset.Colours;
		Kit.FirstAnimated = Level.FirstAnimated;
		std::ranges::transform(Tileset.Tiles, std::back_inserter(Kit.Tiles), TileOf);
		Kit.Painted = std::min(static_cast<int32>(Kit.Tiles.size()), Kit.FirstAnimated);
		Kit.Tiles.resize(static_cast<std::size_t>(Kit.FirstAnimated) + Level.AnimatedTiles.size());
		for (std::size_t Index = 0; Index < Level.AnimatedTiles.size(); ++Index)
		{
			// One animated tile can show another.
			auto First = static_cast<std::size_t>(Level.AnimatedTiles[Index].Frames.front() & Jazz2::TileWord::NumberMask);
			First = First < Kit.Tiles.size() ? First : 0;
			Kit.Tiles[static_cast<std::size_t>(Kit.FirstAnimated) + Index] = Kit.Tiles[First];
		}
		Stage.Value()->LookAt(Kit.Things);
		Kit.SortThings();
		return Kit;
	}
}
