#include "Jazz1/Picture/Passages.h"

#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Play/PlayContext.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 BlockSize = FBlocks::Size;
		constexpr uint8 SkyPixel = FBlocks::SkyPixel;
		/** A mask has a bit for so many pixels each way. */
		constexpr int32 PixelsPerCell = 4;

		bool IsGround(const std::array<uint8, 8>& Mask, int32 X, int32 Y)
		{
			return (Mask[static_cast<std::size_t>(Y / PixelsPerCell)] >> X / PixelsPerCell & 1) != 0;
		}
	}

	FPassages::FPassages(const FLevel& Level, const FBlocks& Blocks, FImageSheet& Sheet)
	{
		constexpr std::ptrdiff_t MostSpecks = BlockSize * BlockSize / 32;
		for (std::size_t Number = 0; Number < Walls.size(); ++Number)
		{
			const std::span<const uint8> Pixels = Blocks.Block(static_cast<int32>(Number));
			const std::array<uint8, 8>& Mask = Level.Masks[Number];
			const bool bIsGround = std::ranges::all_of(Mask, [](uint8 Row) { return Row == 0xff; });
			if (bIsGround || std::ranges::count(Pixels, SkyPixel) > MostSpecks)
			{
				continue;
			}
			std::vector<uint8> Open(Pixels.begin(), Pixels.end());
			std::vector<uint8> Ground(Pixels.begin(), Pixels.end());
			for (std::size_t Place = 0; Place < Pixels.size(); ++Place)
			{
				const auto At = static_cast<int32>(Place);
				(IsGround(Mask, At % BlockSize, At / BlockSize) ? Open : Ground)[Place] = SkyPixel;
			}
			const bool bHasGround = std::ranges::any_of(Mask, [](uint8 Row) { return Row != 0; });
			Walls[Number] = {Sheet.Add(BlockSize, BlockSize, Open), bHasGround ? Sheet.Add(BlockSize, BlockSize, Ground) : FFrameItem::None};
		}
	}

	bool FPassages::IsWall(uint16 TileWord, uint8 Picture) const
	{
		const auto Event = static_cast<uint8>((TileWord & Tile::EventMask) >> 8);
		return Event >= FrontEvent::Flickering && Event <= FrontEvent::WithSky && Walls[Picture].Open != FFrameItem::None;
	}

	void FPassages::MakePale(const FPictureContext& C, uint8 Picture) const
	{
		FFrameItem Pale = C.Frame.Items.back();
		Pale.Image = Walls[Picture].Open;
		Pale.Ink.Colours = ColoursOfPassages;
		C.Frame.Items.push_back(Pale);
	}

	void FPassages::AddInFront(const FPictureContext& C, const FBox& Seen) const
	{
		const int32 LastX = std::min((Seen.X + Seen.Width - 1) / BlockSize, LevelColumns - 1);
		const int32 LastY = std::min((Seen.Y + Seen.Height - 1) / BlockSize, LevelRows - 1);
		for (int32 TileX = std::max(Seen.X, 0) / BlockSize; TileX <= LastX; ++TileX)
		{
			for (int32 TileY = std::max(Seen.Y, 0) / BlockSize; TileY <= LastY; ++TileY)
			{
				const uint16 Word = C.State.Grid[GridIndex(static_cast<uint32>(TileX), static_cast<uint32>(TileY))];
				const uint8 Picture = C.State.BlockPictures[Word & Tile::BlockMask];
				if (!IsWall(Word, Picture))
				{
					continue;
				}
				FFrameItem Block;
				Block.Layer = PlayLayer::InLevel;
				Block.X = TileX * BlockSize;
				Block.Y = TileY * BlockSize;
				Block.Ink = FInk::Clearing(SkyPixel);
				if (Walls[Picture].Ground != FFrameItem::None)
				{
					Block.Image = Walls[Picture].Ground;
					C.Frame.Items.push_back(Block);
				}
				Block.Image = Walls[Picture].Open;
				Block.Ink.Colours = ColoursOfPassages;
				Block.Ink.Own = 1;
				Block.Ink.Below = FInk::AllQuarters - 1;
				C.Frame.Items.push_back(Block);
			}
		}
	}

	FColourSet FPassages::Pale(const FColourSet& Colours, const FColour& Behind)
	{
		FColourSet Made = Colours;
		for (FColour& Colour : Made)
		{
			for (std::size_t Part = 0; Part < Colour.size(); ++Part)
			{
				Colour[Part] = static_cast<uint8>((Colour[Part] + Behind[Part] + 1) / 2);
			}
		}
		return Made;
	}
}
