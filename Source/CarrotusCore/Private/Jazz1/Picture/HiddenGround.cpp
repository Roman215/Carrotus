#include "Jazz1/Picture/HiddenGround.h"

#include "Jazz1/Picture/LevelPlaces.h"
#include "Jazz1/Play/ObjectState.h"
#include "Levels/HiddenWalls.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		FBlockLook LookAt(std::span<const uint8> Pixels, const std::array<uint8, 8>& Mask)
		{
			constexpr std::size_t PixelsPerSpeck = 32;
			const std::size_t Skies = static_cast<std::size_t>(std::ranges::count(Pixels, FBlocks::SkyPixel));
			return {.bIsBlank = Skies == Pixels.size(), .bIsFilled = Skies <= Pixels.size() / PixelsPerSpeck,
				.bIsGround = std::ranges::any_of(Mask, [](uint8 Row) { return Row != 0; }), .bIsWhole = std::ranges::all_of(Mask, [](uint8 Row) { return Row == 0xff; })};
		}

		FLevelLook LookAt(const FLevel& Level, const FBlocks& Blocks)
		{
			std::vector<FBlockLook> Looks(FBlocks::Count);
			for (std::size_t Block = 0; Block < Looks.size(); ++Block)
			{
				// A level begins with none of the blocks that stand for broken ones.
				const bool bStandsForBroken = Block >= FirstBreakingBlock;
				Looks[Block] = LookAt(Blocks.Block(bStandsForBroken ? 0 : static_cast<int32>(Block)), Level.Masks[Block]);
				Looks[Block].bCanBuild = !bStandsForBroken;
			}
			FLevelLook Look(LevelGrid, std::move(Looks));
			for (std::size_t Place = 0; Place < LevelGrid.Count(); ++Place)
			{
				Look.Put(Place, Level.Grid[Place] & Tile::BlockMask);
			}
			return Look;
		}

		/** Ground goes on as ground and the back wall of a room as itself; under all else there is sky. */
		std::vector<uint16> GoOnBelow(const std::vector<uint16>& LastRow, const FLevelLook& Look, const FLevelMason& Mason)
		{
			const auto Blank = std::ranges::find(Look.Blocks, true, &FBlockLook::bIsBlank);
			const uint16 Sky = static_cast<uint16>(Blank == Look.Blocks.end() ? 0 : Blank - Look.Blocks.begin());
			std::vector<uint16> Under;
			Under.reserve(static_cast<std::size_t>(FHiddenGround::RowsBelow) * LevelColumns);
			for (int32 Row = 0; Row < FHiddenGround::RowsBelow; ++Row)
			{
				for (std::size_t TileX = 0; TileX < LastRow.size(); ++TileX)
				{
					const uint16 Above = Row == 0 ? LastRow[TileX] : Under[Under.size() - LastRow.size()];
					const FBlockLook& Block = Look.Blocks[Above & Tile::BlockMask];
					if (Block.bIsGround && Mason.HasStones())
					{
						const uint16 Beside = TileX == 0 ? Sky : Under.back();
						const bool bKnown = !Look.Blocks[Beside & Tile::BlockMask].bIsBlank;
						Under.push_back(static_cast<uint16>(Mason.Choose({bKnown ? int32{Beside & Tile::BlockMask} : UnknownBlock, UnknownBlock, int32{Above & Tile::BlockMask}, UnknownBlock})));
					}
					else
					{
						Under.push_back(Block.bIsBlank || Block.bIsFilled ? Above : Sky);
					}
				}
			}
			return Under;
		}
	}

	FHiddenGround::FHiddenGround(const FLevel& Level, const FBlocks& Blocks) : Covers(LevelGrid.Count(), NoCover)
	{
		// Half of the original's view, and the tile it shows only a part of.
		constexpr int32 TilesAside = 6;
		constexpr int32 TilesUpAndDown = 3;
		const FLevelLook Look = LookAt(Level, Blocks);
		const FLevelMason Mason(Look);
		const FTileSet Places = FindPlaces(Level);
		const FTileSet Seen = Around(LevelGrid, Places, TilesAside, TilesUpAndDown);
		const FHiddenWalls Hidden(Look, Mason, Places, Seen, Seen, false);
		const auto WithoutEvent = [&Level](std::size_t Place) { return static_cast<uint16>(Level.Grid[Place] & ~Tile::EventMask); };
		for (std::size_t Place = 0; Place < Covers.size(); ++Place)
		{
			const FCover& Cover = Hidden.Covers()[Place];
			Covers[Place] = Cover.Kind == FCover::EKind::None ? NoCover : Cover.Kind == FCover::EKind::Block ? static_cast<uint16>(Cover.Number) : WithoutEvent(Cover.Number);
		}
		std::vector<uint16> LastRow;
		for (int32 TileX = 0; TileX < LevelColumns; ++TileX)
		{
			const std::size_t Last = LevelGrid.PlaceOf(TileX, LevelRows - 1);
			LastRow.push_back(static_cast<uint16>(Shown(Last, Level.Grid[Last]) & ~Tile::EventMask));
		}
		Under = GoOnBelow(LastRow, Look, Mason);
	}
}
