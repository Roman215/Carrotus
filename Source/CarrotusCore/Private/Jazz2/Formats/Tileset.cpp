#include "Jazz2/Formats/Tileset.h"

#include "Foundation/LittleEndian.h"
#include "Jazz2/Formats/ByteReader.h"
#include "Jazz2/Formats/FileFrame.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint16 FirstWithMoreTiles = 0x201;

		std::vector<uint32> ReadOffsets(FByteReader& Reader, std::size_t Numbers, std::size_t Count)
		{
			std::vector<uint32> Offsets(Count);
			const std::span<const uint8> All = Reader.Take(Numbers * sizeof(uint32));
			for (std::size_t Index = 0; Index < Count && !All.empty(); ++Index)
			{
				Offsets[Index] = LittleEndian::ReadU32(All, Index * sizeof(uint32));
			}
			return Offsets;
		}

		bool ReadBits(std::span<const uint8> Bytes, std::size_t Offset, FTile::FBits& Out)
		{
			FByteReader Reader(Bytes, Offset);
			for (uint32& Row : Out)
			{
				Row = Reader.U32();
			}
			return Reader.Ok();
		}

		uint32 Turned(uint32 Row)
		{
			uint32 Out = 0;
			for (int32 Column = 0; Column < TileSize; ++Column)
			{
				Out = Out << 1 | (Row >> Column & 1);
			}
			return Out;
		}
	}

	TResult<FTileset> ReadTileset(std::span<const uint8> Bytes)
	{
		const TResult<FFileFrame> Frame = ReadFileFrame(Bytes, "TILE");
		if (!Frame)
		{
			return MakeError("tileset: " + Frame.Error().Message);
		}
		const std::size_t Numbers = Frame->Version < FirstWithMoreTiles ? OldTileNumbers : TileNumbers;
		FTileset Set;
		Set.Name = Frame->Name;
		Set.Checksum = Frame->Checksum;
		FByteReader Reader(Frame->Parts[0]);
		for (FColour& Colour : Set.Colours)
		{
			Colour = {Reader.U8(), Reader.U8(), Reader.U8()};
			Reader.Skip(1);
		}
		const std::size_t Count = Reader.U32();
		if (!Reader.Ok() || Count > Numbers)
		{
			return MakeError("tileset: more tiles than there are numbers");
		}
		// Whether a tile has no holes, which its shown pixels tell too, and a byte that is always 0.
		Reader.Skip(Numbers * 2);
		const std::vector<uint32> Pictures = ReadOffsets(Reader, Numbers, Count);
		Reader.Skip(Numbers * sizeof(uint32));
		const std::vector<uint32> Shown = ReadOffsets(Reader, Numbers, Count);
		Reader.Skip(Numbers * sizeof(uint32));
		const std::vector<uint32> Solid = ReadOffsets(Reader, Numbers, Count);
		if (!Reader.Ok())
		{
			return MakeError("tileset: too short");
		}

		Set.Tiles.resize(Count);
		for (std::size_t Index = 0; Index < Count; ++Index)
		{
			FTile& Tile = Set.Tiles[Index];
			const std::span<const uint8> Pixels = FByteReader(Frame->Parts[1], Pictures[Index]).Take(Tile.Pixels.size());
			if (Pixels.empty() || !ReadBits(Frame->Parts[2], Shown[Index], Tile.Shown) || !ReadBits(Frame->Parts[3], Solid[Index], Tile.Solid))
			{
				return MakeError("tileset: a tile lies outside of its file");
			}
			std::copy(Pixels.begin(), Pixels.end(), Tile.Pixels.begin());
		}
		return Set;
	}

	FTile Flipped(const FTile& Tile)
	{
		FTile Out = Tile;
		for (std::size_t Row = 0; Row < Out.Shown.size(); ++Row)
		{
			const auto Start = Out.Pixels.begin() + static_cast<std::ptrdiff_t>(Row * TileSize);
			std::reverse(Start, Start + TileSize);
			Out.Shown[Row] = Turned(Tile.Shown[Row]);
			Out.Solid[Row] = Turned(Tile.Solid[Row]);
		}
		return Out;
	}
}
