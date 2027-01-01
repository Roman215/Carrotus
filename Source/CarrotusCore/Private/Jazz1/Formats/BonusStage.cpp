#include "Jazz1/Formats/BonusStage.h"

#include "Foundation/LittleEndian.h"
#include "Jazz1/Formats/PackedFile.h"
#include "Jazz1/Formats/SpritePixels.h"
#include "Jazz1/Formats/Sprites.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t MapStart = 0x5a;
		constexpr std::size_t KindSize = 16;
		constexpr std::size_t AnimationSize = 64;
		constexpr std::size_t FirstFrame = 6;
		constexpr std::size_t MapTiles = std::size_t{BonusMapSize} * BonusMapSize;

		/** A file begins with the tile this many rows and columns from the corner, goes round, and lacks the one before that. */
		std::vector<uint8> ReadTiles(FPackedFile& File)
		{
			constexpr std::ptrdiff_t FirstTile = 0x3c * BonusMapSize + 0x3c;
			std::vector<uint8> Tiles(MapTiles);
			File.Packed(std::span(Tiles).first(MapTiles - 1));
			std::rotate(Tiles.begin(), Tiles.end() - FirstTile, Tiles.end());
			return Tiles;
		}

		FBonusKind ReadKind(std::span<const uint8> From)
		{
			FBonusKind Kind;
			Kind.Difficulty = From[4];
			Kind.Animation = static_cast<uint8>(From[5] % FBonusMap::AnimationCount);
			Kind.Effect = static_cast<EBonusEffect>(From[7]);
			Kind.Stack = From[11];
			Kind.Sound = From[13];
			return Kind;
		}

		FBonusAnimation ReadAnimation(std::span<const uint8> From)
		{
			FBonusAnimation Animation;
			Animation.FrameCount = std::min<uint8>(From[FirstFrame], FBonusAnimation::MaxFrames);
			std::copy_n(From.begin() + FirstFrame + 1, FBonusAnimation::MaxFrames, Animation.Sprites.begin());
			return Animation;
		}

		FColourSet ReadColours(FPackedFile& File)
		{
			std::array<uint8, 768> Parts{};
			File.Packed(Parts);
			FColourSet Colours{};
			for (std::size_t Index = 0; Index < Parts.size(); ++Index)
			{
				Colours[Index / 3][Index % 3] = Parts[Index];
			}
			return Colours;
		}

		FBonusSprite ReadSprite(FPackedFile& File, bool bLetter)
		{
			constexpr uint16 OfManySizes = 0xffff;
			FBonusSprite Sprite;
			Sprite.Width = File.U16();
			Sprite.Height = File.U16();
			Sprite.Advance = Sprite.Width;
			const uint16 PlaneSize = File.U16();
			const uint16 Size = File.U16();
			if (PlaneSize == OfManySizes)
			{
				Sprite.bScaled = true;
				std::vector<uint8> Plain(Size);
				File.Raw(Plain);
				Sprite.Pixels.resize(static_cast<std::size_t>(Sprite.Width) * static_cast<std::size_t>(Sprite.Height), FSprite::Clear);
				std::transform(Plain.begin(), Plain.begin() + static_cast<std::ptrdiff_t>(std::min(Plain.size(), Sprite.Pixels.size())),
					Sprite.Pixels.begin(), [](uint8 Pixel) { return Pixel == 0 ? FSprite::Clear : int16{Pixel}; });
				return Sprite;
			}
			// Only a letter's width is one of pixels, and its rows end with some that say nothing.
			const std::size_t Columns = bLetter ? static_cast<std::size_t>(Sprite.Width + PixelsPerColumn - 1) / PixelsPerColumn
											   : static_cast<std::size_t>(Sprite.Width);
			Sprite.Pixels.assign(Columns * static_cast<std::size_t>(Sprite.Height) * PixelsPerColumn, FSprite::Clear);
			if (bLetter)
			{
				FSpritePixels::ReadPlanes(File, PlaneSize, Sprite.Pixels);
			}
			else
			{
				FSpritePixels::ReadMasked(File, Size, PlaneSize, Sprite.Pixels);
			}
			Sprite.Width = static_cast<int32>(Columns) * PixelsPerColumn;
			return Sprite;
		}
	}

	TResult<FBonusMap> ReadBonusMap(std::span<const uint8> Bytes)
	{
		FPackedFile File(Bytes, MapStart);
		FBonusMap Map;
		Map.Ground = File.Text(9);
		File.Skip(9 + 13);
		Map.Music = File.Text(13);
		std::vector<uint8> Animations(FBonusMap::AnimationCount * AnimationSize);
		File.Raw(Animations);
		File.Skip(0x200);
		Map.Tiles = ReadTiles(File);
		std::array<uint8, FBonusMap::KindCount * KindSize> Kinds{};
		File.Packed(Kinds);
		Map.Objects = ReadTiles(File);
		for (uint16& Rate : Map.SoundRates)
		{
			Rate = File.U16();
		}
		for (std::string& Name : Map.SoundNames)
		{
			Name = File.Text(9);
		}
		File.Skip(2);
		Map.Seconds = File.S16();
		Map.Gems = File.S16();
		Map.StartColumn = File.S16();
		Map.StartRow = File.S16();
		if (File.HasFailed())
		{
			return MakeError("a bonus stage's map is damaged");
		}
		for (std::size_t Index = 0; Index < Map.Kinds.size(); ++Index)
		{
			Map.Kinds[Index] = ReadKind(std::span(Kinds).subspan(Index * KindSize, KindSize));
		}
		for (std::size_t Index = 0; Index < Map.Animations.size(); ++Index)
		{
			Map.Animations[Index] = ReadAnimation(std::span(Animations).subspan(Index * AnimationSize, AnimationSize));
		}
		return Map;
	}

	TResult<FBonusGround> ReadBonusGround(std::span<const uint8> Bytes)
	{
		/** The horizon's rows are longer than it is: there is room for their beginning once more. The lowest are never shown. */
		constexpr std::size_t RowInFile = 832;
		constexpr std::size_t RowsInFile = 32;
		constexpr std::size_t PixelsInFile = 64000;
		FPackedFile File(Bytes);
		FBonusGround Ground;
		std::vector<uint8> Horizon(RowInFile * RowsInFile);
		File.Packed(Horizon);
		Ground.Colours = ReadColours(File);
		Ground.Tiles.resize(FBonusGround::TileCount * FBonusGround::TilePixels);
		File.Packed(std::span(Ground.Tiles).first(PixelsInFile));
		if (File.HasFailed())
		{
			return MakeError("a bonus stage's ground is damaged");
		}
		for (std::size_t Row = 0; Row < FBonusGround::HorizonHeight; ++Row)
		{
			const auto Start = Horizon.begin() + static_cast<std::ptrdiff_t>(Row * RowInFile);
			Ground.Horizon.insert(Ground.Horizon.end(), Start, Start + FBonusGround::HorizonWidth);
		}
		return Ground;
	}

	TResult<FBonusSprites> ReadBonusSprites(std::span<const uint8> Bytes)
	{
		FPackedFile File(Bytes);
		FBonusSprites Set;
		const int32 Count = File.U16();
		Set.FirstLetter = File.U16();
		for (int32 Index = 0; Index < Count && !File.HasFailed(); ++Index)
		{
			Set.Sprites.push_back(ReadSprite(File, Index >= Set.FirstLetter));
		}
		if (File.HasFailed() || Set.FirstLetter > Count)
		{
			return MakeError("the bonus stages' sprites are damaged");
		}
		return Set;
	}
}
