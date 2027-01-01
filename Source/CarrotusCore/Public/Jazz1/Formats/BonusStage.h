#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** A bonus stage's map is a square of so many tiles, and a tile a square of so many pixels. */
	inline constexpr int32 BonusMapSize = 256;
	inline constexpr int32 BonusTileSize = 32;

	enum class EBonusEffect : uint8
	{
		None = 0,
		/** Another minute. */
		Time = 1,
		Gem = 2,
		/** The way out, without a prize. */
		Exit = 7,
		/** Sends the player back the way they came, and stays. */
		Bouncer = 8,
	};

	/** What an object of a bonus stage is. */
	struct FBonusKind
	{
		uint8 Difficulty = 0;
		uint8 Animation = 0;
		EBonusEffect Effect = EBonusEffect::None;
		/** How many more of its picture stand on top of the first. What is stacked cannot be jumped over. */
		uint8 Stack = 0;
		uint8 Sound = 0;
	};

	struct FBonusAnimation
	{
		static constexpr int32 MaxFrames = 19;

		uint8 FrameCount = 0;
		std::array<uint8, MaxFrames> Sprites{};
	};

	/** BONUSMAP.nnn: a bonus stage. */
	struct FBonusMap
	{
		static constexpr int32 KindCount = 16;
		static constexpr int32 AnimationCount = 32;
		static constexpr int32 SoundCount = 16;

		/** The file its ground comes from, without an ending. */
		std::string Ground;
		std::string Music;
		/** Row by row: the number of each tile, and of the kind of the object on it, 0 for none. */
		std::vector<uint8> Tiles;
		std::vector<uint8> Objects;
		std::array<FBonusKind, KindCount> Kinds{};
		std::array<FBonusAnimation, AnimationCount> Animations{};
		std::array<uint16, SoundCount> SoundRates{};
		std::array<std::string, SoundCount> SoundNames{};
		int16 Seconds = 0;
		int16 Gems = 0;
		/** The tile the player starts in, from a corner of the map's own. */
		int16 StartColumn = 0;
		int16 StartRow = 0;
	};

	/** What a bonus stage's ground is made of, and what stands at its horizon. */
	struct FBonusGround
	{
		static constexpr std::size_t TilePixels = std::size_t{BonusTileSize} * BonusTileSize;
		static constexpr std::size_t TileCount = 64;
		static constexpr int32 HorizonWidth = 512;
		static constexpr int32 HorizonHeight = 20;

		/** Tile after tile, row by row. The game's own files leave the last one and a half empty. */
		std::vector<uint8> Tiles;
		/** Goes round and joins its own beginning. */
		std::vector<uint8> Horizon;
		FColourSet Colours{};
	};

	/** A picture of BONUS.000, row by row; -1 lets through what is behind it. */
	struct FBonusSprite
	{
		int32 Width = 0;
		int32 Height = 0;
		/** Drawn in many sizes, by how near it is. */
		bool bScaled = false;
		/** How far the next letter stands from this one. */
		int32 Advance = 0;
		std::vector<int16> Pixels;
	};

	struct FBonusSprites
	{
		std::vector<FBonusSprite> Sprites;
		/** From this one on they are letters: A to Z, the digits, and : ! / . */
		int32 FirstLetter = 0;
	};

	CARROTUSCORE_API TResult<FBonusMap> ReadBonusMap(std::span<const uint8> Bytes);
	CARROTUSCORE_API TResult<FBonusGround> ReadBonusGround(std::span<const uint8> Bytes);
	CARROTUSCORE_API TResult<FBonusSprites> ReadBonusSprites(std::span<const uint8> Bytes);
}
