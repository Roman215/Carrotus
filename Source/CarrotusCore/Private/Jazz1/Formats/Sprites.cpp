#include "Jazz1/Formats/Sprites.h"

#include "Jazz1/Formats/PackedFile.h"
#include "Jazz1/Formats/SpritePixels.h"

#include <algorithm>
#include <string>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 NoPicture = 0xffff;
		constexpr uint8 NotUsed = 0xff;

		enum class EPacking
		{
			/** Four planes, each every fourth pixel; one colour is clear. */
			Planes,
			/** A mask per cell, then only the cells that show anything. */
			Masked,
		};

		struct FPicture
		{
			uint16 Size = 0;
			uint16 RowsSize = 0;
			uint16 Shown = 0;
			EPacking Packing = EPacking::Planes;
		};

		void ReadPicture(FPackedFile& File, const FPicture& Picture, FSprite& Sprite)
		{
			Sprite.Pixels.assign(std::size_t{Sprite.Columns} * Sprite.Rows * PixelsPerColumn, FSprite::Clear);
			Sprite.bPlanes = Picture.Packing == EPacking::Planes;
			if (Sprite.bPlanes)
			{
				FSpritePixels::ReadPlanes(File, Picture.Size, Sprite.Pixels);
			}
			else
			{
				File.Skip(Picture.RowsSize);
				FSpritePixels::ReadMasked(File, Picture.Size, Picture.Shown, Sprite.Pixels);
			}
		}

		/** The next sprite of a file, or nothing where its place is empty. */
		bool ReadSprite(FPackedFile& File, FSprite& Sprite)
		{
			const uint16 Columns = File.U16();
			if (Columns == NoPicture || File.HasFailed())
			{
				return false;
			}
			Sprite.Columns = static_cast<uint8>(Columns);
			Sprite.Rows = static_cast<uint8>(File.U16());
			FPicture Picture;
			Picture.Size = File.U16();
			Picture.RowsSize = File.U16();
			Picture.Shown = File.U16();
			Picture.Packing = Picture.Shown == 0xffff ? EPacking::Planes : EPacking::Masked;
			ReadPicture(File, Picture, Sprite);
			return true;
		}
	}

	TResult<FSpriteSet> ReadSprites(std::span<const uint8> Main, std::span<const uint8> Letters, std::span<const uint8> World)
	{
		FSpriteSet Set;

		FPackedFile WorldFile(World);
		const std::size_t WorldCount = WorldFile.U16();
		if (WorldCount > FirstLetter)
		{
			return MakeError("a world has more sprites than there are places for");
		}
		Set.WorldCount = static_cast<int32>(WorldCount);
		WorldFile.Raw(std::span(Set.EdgeColumns).first(WorldCount));
		WorldFile.Raw(std::span(Set.EdgeRows).first(WorldCount));

		FPackedFile MainFile(Main);
		const std::size_t MainCount = MainFile.U16();
		for (std::size_t Index = 0; Index < std::min<std::size_t>(MainCount, FirstLetter); ++Index)
		{
			FSprite& Sprite = Set.Sprites[Index];
			// The size of a sprite the world does without stays known; only its picture goes.
			if (ReadSprite(MainFile, Sprite) && Set.EdgeColumns[Index] == NotUsed && Set.EdgeRows[Index] == NotUsed)
			{
				Sprite.Pixels.clear();
			}
		}
		for (std::size_t Index = 0; Index < WorldCount; ++Index)
		{
			Set.bOfWorld[Index] = ReadSprite(WorldFile, Set.Sprites[Index]);
		}

		FPackedFile LetterFile(Letters);
		const std::size_t LetterCount = LetterFile.U16();
		for (std::size_t Index = FirstLetter; Index < std::min<std::size_t>(FirstLetter + LetterCount, SpriteCount - 1); ++Index)
		{
			FSprite& Sprite = Set.Sprites[Index];
			Sprite.Columns = static_cast<uint8>(LetterFile.U16());
			Sprite.Rows = static_cast<uint8>(LetterFile.U16());
			FPicture Picture;
			Picture.Size = LetterFile.U16();
			LetterFile.Skip(2);
			ReadPicture(LetterFile, Picture, Sprite);
		}
		if (MainFile.HasFailed() || WorldFile.HasFailed() || LetterFile.HasFailed())
		{
			return MakeError("the sprites are damaged");
		}
		return Set;
	}
}
