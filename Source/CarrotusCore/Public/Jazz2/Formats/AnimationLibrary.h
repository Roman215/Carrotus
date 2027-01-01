#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <functional>
#include <memory>
#include <span>
#include <vector>

namespace Carrotus::Jazz2
{
	struct FAnimation
	{
		/** The first of its sprites in the set. */
		uint16 First = 0;
		uint16 Count = 0;
		/** Pictures a second. */
		uint16 Rate = 0;
	};

	/** A place on a sprite, from its left upper corner or, for the hot spot, the corner from the place. */
	struct FSpot
	{
		int16 X = 0;
		int16 Y = 0;
	};

	struct FSprite
	{
		uint16 Width = 0;
		uint16 Height = 0;
		/** Where it stands on the ground. */
		FSpot Cold;
		/** Added to an object's place it gives the corner where the picture begins. */
		FSpot Hot;
		FSpot Gun;
		bool bTranslucent = false;
		/** Whether others can touch it: then all that is drawn of it is solid. */
		bool bTouchable = false;
		/** Where its rows' starts stand in the set. */
		uint32 FirstRow = 0;
	};

	struct FSample
	{
		uint32 Rate = 0;
		bool bLoops = false;
		uint32 LoopStart = 0;
		/** The value behind the loop's last. */
		uint32 LoopEnd = 0;
		std::vector<int16> Values;
		/** The rate of the game's own sound where this one is heard for it: what play says of rates is meant for that. */
		uint32 GameRate = 0;
	};

	/** The codes a sprite's rows are made of: up to 127 pixels left out, or as many that follow, or the row's end. */
	namespace SpriteCode
	{
		inline constexpr uint8 EndOfRow = 0x80;
		inline constexpr uint8 CountMask = 0x7f;
	}

	/** What belongs together: a figure or a kind of thing with all its pictures and sounds. */
	struct FAnimationSet
	{
		std::vector<FAnimation> Animations;
		std::vector<FSprite> Sprites;
		/** Where each sprite's rows begin in Codes; every row is known to fit its sprite. */
		std::vector<uint32> Rows;
		std::vector<uint8> Codes;
		/** The number of its first sample among those of all sets. */
		std::size_t FirstSample = 0;
		std::vector<FSample> Samples;
		/** The set as the game has it, where this one is only shown and heard in its place: then play goes by that, for its shapes and its times. */
		std::shared_ptr<const FAnimationSet> Own;

		/** Goes through a row's runs of pixels: Draw(column, pixels). */
		template <typename FDraw>
		void EachRun(const FSprite& Sprite, int32 Row, FDraw Draw) const
		{
			const uint8* Code = Codes.data() + Rows[Sprite.FirstRow + static_cast<std::size_t>(Row)];
			for (int32 Column = 0; *Code != SpriteCode::EndOfRow;)
			{
				const int32 Count = *Code & SpriteCode::CountMask;
				if ((*Code++ & SpriteCode::EndOfRow) != 0)
				{
					Draw(Column, std::span<const uint8>(Code, static_cast<std::size_t>(Count)));
					Code += Count;
				}
				Column += Count;
			}
		}
	};

	/** The file all sprites and sounds stand in. A set is unpacked when it is first asked for, as a level needs only a few, and kept, as the next needs mostly the same. */
	class FAnimationLibrary
	{
	public:
		CARROTUSCORE_API static TResult<FAnimationLibrary> Open(std::vector<uint8> Bytes);

		int32 SetCount() const { return static_cast<int32>(Offsets.size()); }
		CARROTUSCORE_API TResult<std::shared_ptr<const FAnimationSet>> ReadSet(int32 Number) const;
		/** Unpacks all sets, several at once: for who is about to read most of them. */
		CARROTUSCORE_API void ReadAll() const;

		/** Gives another set for the one of a number, or the same. */
		using FChange = std::function<std::shared_ptr<const FAnimationSet>(int32, std::shared_ptr<const FAnimationSet>)>;
		/** What every set goes through that is read from now on. */
		void ChangeWith(FChange InChange) { Change = std::move(InChange); }

	private:
		TResult<FAnimationSet> Unpack(std::size_t Offset) const;
		void Keep(std::size_t Index, std::shared_ptr<const FAnimationSet> Own) const;

		std::vector<uint8> Bytes;
		std::vector<uint32> Offsets;
		mutable std::vector<std::shared_ptr<const FAnimationSet>> Unpacked;
		FChange Change;
	};
}
