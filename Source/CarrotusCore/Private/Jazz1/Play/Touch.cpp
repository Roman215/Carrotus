#include "Jazz1/Play/Touch.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 LongestChain = 10;

		/** Asks Test of the place and sprite of every link of an animation's chain until one says yes. */
		template <typename TTest>
		bool AnyLink(const FPlayContext& C, int32 Frame, int32 Y, int32 Column, int32 Number, const TTest& Test)
		{
			for (int32 Link = 0; Link < LongestChain; ++Link)
			{
				const FAnimation& Animation = C.Animation(Number);
				if (Animation.FrameCount == 0)
				{
					return false;
				}
				const std::size_t Picture = FrameOf(Animation, Frame);
				const uint16 Sprite = Animation.Sprites[Picture];
				if (Sprite != NoSprite && Test(Column + Animation.Columns[Picture], Y + Animation.Rows[Picture], Sprite))
				{
					return true;
				}
				if (Animation.Next == 0)
				{
					return false;
				}
				Column += Animation.NextColumn;
				Y += Animation.NextRow;
				Number = Animation.Next;
			}
			return false;
		}
	}

	bool SpriteTouchesFigure(const FPlayContext& C, int32 Y, int32 Column, int32 Sprite, int32 Frame, int32 FigureY, int32 FigureColumn, int32 Animation)
	{
		const int32 Right = Column + C.SpriteWidth(Sprite);
		const int32 Bottom = Y + C.SpriteHeight(Sprite);
		return AnyLink(C, Frame, FigureY, FigureColumn, Animation, [&](int32 LinkColumn, int32 LinkY, int32 Picture) {
			return Right > LinkColumn + 1 && LinkColumn + C.SpriteWidth(Picture) > Column && Bottom > LinkY
				&& LinkY + C.SpriteHeight(Picture) > Y;
		});
	}

	FBox PlayerBox(const FPlayContext& C)
	{
		const FPlayer& Player = C.S.Player;
		const FAnimation& Animation = C.Animation(Player.Animation);
		if (Animation.FrameCount == 0)
		{
			return {};
		}
		const std::size_t Picture = static_cast<uint16>(Player.Frame) % Animation.FrameCount;
		const int32 Column = Player.Column + Animation.Columns[Picture];
		const int32 Top = Player.Y + Animation.Rows[Picture];
		// What has stopped a blow is hit by it: a wall beside the body, or the ground.
		const bool bStrikes = C.ShowsGuest() && C.Guest->Strikes();
		const int32 Aside = bStrikes ? 3 : 0;
		const int32 Below = bStrikes ? 4 : 0;
		return {static_cast<int16>(Column + 1 - Aside), static_cast<int16>(Top),
			static_cast<int16>(Column - 1 + C.SpriteWidth(Animation.Sprites[Picture]) + Aside),
			static_cast<int16>(Top + C.SpriteHeight(Animation.Sprites[Picture]) + Below)};
	}

	bool BoxTouchesObject(const FPlayContext& C, const FBox& Box, int32 Frame, int32 ObjectY, int32 ObjectColumn, int32 Animation)
	{
		return AnyLink(C, Frame, ObjectY, ObjectColumn, Animation, [&](int32 LinkColumn, int32 LinkY, int32 Picture) {
			return Box.Right > LinkColumn && LinkColumn + C.SpriteWidth(Picture) > Box.Left && Box.Bottom > LinkY
				&& LinkY + C.SpriteHeight(Picture) > Box.Top;
		});
	}
}
