#pragma once

#include "Foundation/Types.h"
#include "Jazz1/Formats/Level.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** How many of each the original has room for, which is all that a view of its own width uses. */
	namespace OriginalRoom
	{
		inline constexpr int32 Objects = 48;
		inline constexpr int32 Shots = 16;
		inline constexpr int32 Effects = 16;
		inline constexpr int32 Pieces = 8;
		inline constexpr int32 Bridges = 4;
	}

	/** Room for a larger view, which has more in sight at once. Things keep each other's numbers in a byte. */
	inline constexpr int32 ObjectCount = 256;
	inline constexpr int32 ShotCount = 64;
	inline constexpr int32 EffectCount = 64;
	inline constexpr int32 PieceCount = 32;
	inline constexpr int32 BridgeCount = 16;

	inline constexpr int32 BreakingBlockCount = 16;
	inline constexpr int32 FirstBreakingBlock = 0xf0;
	inline constexpr int32 SparkCount = 256;

	struct FObject : FEvent
	{
		uint8 TileX = 0;
		uint8 TileY = 0;
		int16 HomeX = 0;
		int16 HomeY = 0;
		int16 X = 0;
		int16 Y = 0;
	};

	struct FShot
	{
		static constexpr uint8 KindMask = 0x1f;
		static constexpr uint8 FromPlayer = 0x20;
		static constexpr uint8 Falls = 0x40;
		static constexpr uint8 NatureMask = 0xc0;

		int16 X = 0;
		int16 Y = 0;
		int8 SpeedX = 0;
		int8 SpeedY = 0;
		uint8 Life = 0;
		int8 Bounces = 0;
		uint16 Sprite = 0;
		uint8 Flags = 0;
		/** How much further down Jazz's would fly: a guest holds their weapon higher up, but what he would hit is hit all the same. */
		uint8 RowsBelow = 0;
		/** How much higher it is seen than it is: the bird over a guest flies higher than Jazz's, but hits the same. */
		uint8 RowsRaised = 0;
		/** Which player's it is, where it is one's. */
		uint8 Owner = 0;
	};

	/** An animation that plays once in its place. */
	struct FEffect
	{
		/** Beside the frame, for one in front of everything. */
		static constexpr uint8 InFront = 0x80;

		int16 X = 0;
		int16 Y = 0;
		uint8 Animation = 0;
		uint8 Frame = 0;
	};

	enum class EPiece : uint8
	{
		/** Falls and plays once. */
		Animation,
		/** One sprite, thrown. */
		Sprite,
		/** Floats up out of the picture. */
		Rising,
		/** Falls slowly and plays on. */
		Playing,
		/** Falls showing its first picture. */
		Still,
	};

	struct FPiece
	{
		int16 X = 0;
		int16 Y = 0;
		int8 SpeedX = 0;
		int8 SpeedY = 0;
		uint16 Animation = 0;
		uint8 Frame = 0;
		EPiece Kind = EPiece::Animation;
	};

	/** A spark that circles where an invulnerable player went. */
	struct FSpark
	{
		uint8 Angle = 0;
		uint8 Left = 0;
		int16 X = 0;
		int16 Y = 0;
	};

	/** A hanging bridge that gives way under the player. */
	struct FBridge
	{
		static constexpr int32 MaxPlanks = 32;

		struct FPlank
		{
			int16 Y = 0;
			int16 LowestY = 0;
		};

		bool bUsed = false;
		int16 X = 0;
		int16 Y = 0;
		uint8 Pressed = 0;
		uint8 LastPlank = 0;
		uint16 Sprite = 0;
		uint8 PlankWidth = 0;
		uint8 PlankHeight = 0;
		std::array<FPlank, MaxPlanks> Planks{};
	};

	/** A drop in the whirl around one of the big ones. */
	struct FDrop
	{
		int16 Angle = 0;
		int16 Radius = 0;
		int16 Rise = 0;
	};

	/** The enemy whose strength the bar shows, how it goes down, and what those around it have to know. */
	struct FBoss
	{
		static constexpr int32 DropCount = 32;

		int16 Fall = 0;
		int16 Health = 0;
		int16 Object = 0;
		int16 BarFrame = 0;
		int16 Shielded = 0;
		int16 Followers = 0;
		int16 LeaderX = 0;
		int16 LeaderY = 0;
		int16 LeaderDirection = 0;
		int16 LeaderGoal = 0;
		std::array<FDrop, DropCount> Drops{};
	};
}
