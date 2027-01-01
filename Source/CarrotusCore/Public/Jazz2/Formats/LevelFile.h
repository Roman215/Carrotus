#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace Carrotus::Guests
{
	struct FFirstThings;
}

namespace Carrotus::Jazz2
{
	inline constexpr int32 LayerCount = 8;
	/** The layer things live in; those before it lie in front, those after it behind. */
	inline constexpr int32 PlayLayer = 3;
	inline constexpr int32 MostAnimatedTiles = 128;

	/** A tile's word: its number, and whether left and right are swapped. */
	namespace TileWord
	{
		inline constexpr uint16 NumberMask = 0x0fff;
		inline constexpr uint16 Flipped = 0x1000;
	}

	/** Four tiles side by side: layers are made of them, and equal ones are shared. */
	using FTileGroup = std::array<uint16, 4>;

	/** What a cell of the play layer says of the thing that stands there. */
	namespace EventWord
	{
		inline constexpr uint32 NumberMask = 0xff;
		inline constexpr int32 DifficultyShift = 8;
		inline constexpr uint32 DifficultyMask = 3;
		inline constexpr uint32 Illuminated = 0x400;
		/** Set while an object made from it is awake. */
		inline constexpr uint32 Awake = 0x800;
		/** From here on up stand the event's own numbers, packed one after another. */
		inline constexpr int32 ParameterShift = 12;
	}

	/** How a tile stands in the level, beside its picture. */
	enum class ETileKind : uint8
	{
		Plain = 0,
		Translucent = 1,
		Caption = 4,
	};

	struct FLayer
	{
		enum EFlags : uint32
		{
			RepeatsX = 1,
			RepeatsY = 2,
			LimitsView = 4,
			Textured = 8,
			Stars = 0x10,
		};

		uint32 Flags = 0;
		uint8 Kind = 0;
		/** Layers without tiles have sizes all the same. */
		bool bHasTiles = false;
		int32 Width = 0;
		/** The width up to where a repeated layer meets its next copy at a whole group. */
		int32 RepeatedWidth = 0;
		int32 Height = 0;
		int32 Depth = 0;
		uint8 Detail = 0;
		int32 WaveX = 0;
		int32 WaveY = 0;
		/** 65536 is as fast as the view. */
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		int32 OwnSpeedX = 0;
		int32 OwnSpeedY = 0;
		uint8 TextureMode = 0;
		FColour TextureFade{};
		/** Row by row, GroupsAcross to a row. */
		std::vector<uint16> Groups;

		int32 GroupsAcross() const { return (RepeatedWidth + 3) / 4; }
	};

	struct FAnimatedTile
	{
		static constexpr int32 MostFrames = 64;

		uint16 Wait = 0;
		uint16 RandomWait = 0;
		uint16 PingPongWait = 0;
		bool bPingPong = false;
		/** Pictures a second. */
		uint8 Rate = 0;
		uint8 FrameCount = 0;
		std::array<uint16, MostFrames> Frames{};
	};

	struct FLevelFile
	{
		static constexpr int32 HelpTexts = 16;

		std::string Name;
		std::string Tileset;
		std::string BonusLevel;
		std::string NextLevel;
		std::string SecretLevel;
		std::string Music;
		std::array<std::string, HelpTexts> Help;

		uint8 LeastLight = 0;
		uint8 StartLight = 0;
		/** Two players see the level side by side instead of one above the other. */
		bool bSplitsUpright = false;

		std::array<FLayer, LayerCount> Layers;
		std::vector<FTileGroup> Groups;
		/** A word for each cell of the play layer, row by row. */
		std::vector<uint32> Events;

		/** Events that belong to a tile wherever it stands. */
		std::vector<uint32> TileEvents;
		std::vector<uint8> TileKinds;
		/** The animated tiles have the last numbers, from FirstAnimated on. */
		int32 FirstAnimated = 0;
		std::vector<FAnimatedTile> AnimatedTiles;

		uint32 Checksum = 0;

		/** What it has of the first game's things; nothing in the game's own levels. */
		std::shared_ptr<const Guests::FFirstThings> Lent;
	};

	CARROTUSCORE_API TResult<FLevelFile> ReadLevelFile(std::span<const uint8> Bytes);

	/** What a list of levels shows of one. */
	struct FLevelHeading
	{
		std::string Name;
		/** Its maker wants it found from another level, and not in a list. */
		bool bIsHidden = false;
	};
	/** Reads no more of the file than that. */
	CARROTUSCORE_API TResult<FLevelHeading> ReadLevelHeading(std::span<const uint8> Bytes);
}
