#include "Jazz1/Play/AnimationBytes.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 AnimationSize = 64;
		constexpr int32 SpritesAt = 7;
		constexpr int32 ColumnsAt = SpritesAt + FAnimation::MaxFrames;
		constexpr int32 RowsAt = ColumnsAt + FAnimation::MaxFrames;

		/** A byte of the animations as they lie in the level's file, one after the other. */
		uint8 ByteAt(const FPlayContext& C, int32 Animation, int32 Offset)
		{
			const int32 Place = Animation * AnimationSize + Offset;
			const FAnimation& Found = C.Animation(Place / AnimationSize);
			const int32 At = Place % AnimationSize;
			if (At >= RowsAt)
			{
				return static_cast<uint8>(Found.Rows[static_cast<std::size_t>(At - RowsAt)]);
			}
			if (At >= ColumnsAt)
			{
				return static_cast<uint8>(Found.Columns[static_cast<std::size_t>(At - ColumnsAt)]);
			}
			if (At >= SpritesAt)
			{
				return static_cast<uint8>(Found.Sprites[static_cast<std::size_t>(At - SpritesAt)]);
			}
			const std::array<uint8, SpritesAt> Head{static_cast<uint8>(Found.MuzzleColumn), static_cast<uint8>(Found.MuzzleRow), Found.Next,
				static_cast<uint8>(Found.NextColumn), static_cast<uint8>(Found.NextRow), static_cast<uint8>(Found.Height), Found.FrameCount};
			return Head[static_cast<std::size_t>(At)];
		}
	}

	FLoosePicture LoosePicture(const FPlayContext& C, int32 Animation, int32 Frame)
	{
		// Those of what a level was brought are too large for a byte.
		const uint16 Sprite = Frame >= 0 && Frame < FAnimation::MaxFrames ? C.Animation(Animation).Sprites[static_cast<std::size_t>(Frame)] : ByteAt(C, Animation, SpritesAt + Frame);
		return {Sprite, static_cast<int8>(ByteAt(C, Animation, ColumnsAt + Frame)),
			static_cast<int8>(ByteAt(C, Animation, RowsAt + Frame))};
	}
}
