#include "Jazz2/Play/StepContext.h"

#include <algorithm>
#include <bit>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 EnoughPixels = 8;
		constexpr int32 WordBits = 64;

		/** Where a thing's picture lies in the level, in whole pixels. */
		struct FBounds
		{
			const FLoadedFrame* Frame = nullptr;
			bool bLooksLeft = false;
			uint32 Left = 0;
			int32 Top = 0;

			uint32 Right() const { return Left + Frame->Width; }
			int32 Bottom() const { return Top + Frame->Height; }
		};

		FBounds BoundsOf(const FLoadedFrame& Frame, int32 X, int32 Y, int32 Direction)
		{
			const int32 Column = X / Pixel;
			FBounds Bounds;
			Bounds.Frame = &Frame;
			Bounds.bLooksLeft = Direction < 0;
			Bounds.Left = static_cast<uint32>(Bounds.bLooksLeft ? Column - Frame.Hot.X - Frame.Width : Column + Frame.Hot.X);
			Bounds.Top = Y / Pixel + Frame.Hot.Y;
			return Bounds;
		}

		/** 64 pixels of a row from Start on, zeros after its end. */
		uint64 PixelsFrom(std::span<const uint64> Row, uint32 Start)
		{
			const std::size_t Word = Start / WordBits;
			const int32 Shift = static_cast<int32>(Start % WordBits);
			uint64 Pixels = Word < Row.size() ? Row[Word] >> Shift : 0;
			if (Shift != 0 && Word + 1 < Row.size())
			{
				Pixels |= Row[Word + 1] << (WordBits - Shift);
			}
			return Pixels;
		}

		int32 CountShared(const FAnimationBank& Bank, const FBounds& First, const FBounds& Second)
		{
			if (!First.Frame->bTouchable || !Second.Frame->bTouchable)
			{
				return 0;
			}
			// Without a sign, so that what reaches over the level's left edge meets nothing there, as in the original.
			const uint32 Left = std::max(First.Left, Second.Left);
			const uint32 Right = std::min(First.Right(), Second.Right());
			const int32 Top = std::max(First.Top, Second.Top);
			const int32 Bottom = std::min(First.Bottom(), Second.Bottom());
			if (First.Right() <= Second.Left || Second.Right() <= First.Left || Bottom <= Top)
			{
				return 0;
			}
			int32 Count = 0;
			for (int32 Y = Top; Y < Bottom; ++Y)
			{
				const std::span<const uint64> FirstRow = Bank.SolidRow(*First.Frame, First.bLooksLeft, Y - First.Top);
				const std::span<const uint64> SecondRow = Bank.SolidRow(*Second.Frame, Second.bLooksLeft, Y - Second.Top);
				for (uint32 X = Left; X < Right; X += WordBits)
				{
					Count += std::popcount(PixelsFrom(FirstRow, X - First.Left) & PixelsFrom(SecondRow, X - Second.Left));
				}
				if (Count >= EnoughPixels)
				{
					return EnoughPixels;
				}
			}
			return Count;
		}
	}

	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& First, const FObject& Second)
	{
		return CountShared(Bank, BoundsOf(Bank.Frame(First.Frame), First.X, First.Y, First.Direction),
			BoundsOf(Bank.Frame(Second.Frame), Second.X, Second.Y, Second.Direction));
	}

	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& Object, const FPlayer& Player) { return CountSharedPixels(Bank, Object, Player, Player.Frame); }

	int32 CountSharedPixels(const FAnimationBank& Bank, const FObject& Object, const FPlayer& Player, int32 Frame)
	{
		return CountShared(Bank, BoundsOf(Bank.Frame(Object.Frame), Object.X, Object.Y, Object.Direction),
			BoundsOf(Bank.Frame(Frame), Player.X, Player.Y, Player.Direction));
	}
}
