#include "Jazz1/Play/DropThrough.h"
#include "Jazz1/Play/ObjectAct.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Where the player's feet are, and where a plank carries them. */
		constexpr int32 Feet = 0x1f;
		constexpr int32 Tread = 0x1e;

		FBridge& BridgeOf(FPlayContext& C, const FObject& Object)
		{
			return C.S.Bridges[Object.F % BridgeCount];
		}

		/** Gives way under whoever stands on it: true if somebody does. */
		bool CarryPlayer(FPlayer& Player, FBridge& Bridge)
		{
			int32 X = Bridge.X;
			for (uint8 Number = 1; Number <= Bridge.LastPlank; ++Number)
			{
				FBridge::FPlank& Plank = Bridge.Planks[Number];
				const int32 Foot = Player.Y + Feet;
				if (Player.Column <= X && X < Player.Column + 8 && Plank.Y < Foot && Foot <= Plank.Y + Bridge.PlankHeight)
				{
					if (IsDroppedThrough(Player))
					{
						return false;
					}
					Bridge.Pressed = Number;
					Player.SpeedY = 0;
					Plank.Y = std::min(static_cast<int16>(Plank.Y + 1), Plank.LowestY);
					Player.Y = static_cast<int16>(Plank.Y - Tread);
					Player.bOnBridge = true;
					return true;
				}
				X += Bridge.PlankWidth;
			}
			return false;
		}

		/** Every plank follows the one that is pressed. */
		void Bend(FBridge& Bridge)
		{
			const int32 Pressed = Bridge.Pressed;
			const int32 Last = Bridge.LastPlank;
			const int32 Depth = Bridge.Planks[Bridge.Pressed].Y - Bridge.Y;
			for (int32 Number = 0; Number < Pressed; ++Number)
			{
				Bridge.Planks[static_cast<std::size_t>(Number)].Y =
					static_cast<int16>(Bridge.Y + Sine(Number * (0x100 / Pressed), Depth));
			}
			for (int32 Number = Pressed + 1; Number <= Last; ++Number)
			{
				Bridge.Planks[static_cast<std::size_t>(Number)].Y =
					static_cast<int16>(Bridge.Y - Sine((Number - Last) * (0x100 / (Last - Pressed + 1)), Depth));
			}
		}
	}

	void HangBridge(FPlayContext& C, FObject& Object)
	{
		const std::span<const FBridge> Room = C.Room(C.S.Bridges, OriginalRoom::Bridges);
		uint8 Place = 0;
		while (Place < Room.size() - 1 && Room[Place].bUsed)
		{
			++Place;
		}
		Object.Kind = ObjectKind::Platform;
		Object.F = Place;
		FBridge& Bridge = C.S.Bridges[Place];
		Bridge.bUsed = true;
		Bridge.X = Object.X;
		Bridge.Y = Object.Y;
		Bridge.Pressed = 0;
		Bridge.LastPlank = std::min(static_cast<uint8>(Object.A - 1), static_cast<uint8>(FBridge::MaxPlanks - 1));
		Bridge.Sprite = C.Animation(Object.AnimationLeft).Sprites[0];
		Bridge.PlankWidth = Object.C;
		Bridge.PlankHeight = static_cast<uint8>(C.SpriteHeight(Bridge.Sprite));
		const int32 Turn = 0x200 / std::max<int32>(Bridge.LastPlank, 1);
		for (int32 Number = 0; Number <= Bridge.LastPlank; ++Number)
		{
			Bridge.Planks[static_cast<std::size_t>(Number)] = {Object.Y, static_cast<int16>(Object.Y + Sine(Number * Turn, Object.B))};
		}
	}

	void ReleaseBridge(FPlayContext& C, const FObject& Object)
	{
		BridgeOf(C, Object).bUsed = false;
	}

	void SwayBridge(FObjectAct& Act)
	{
		FBridge& Bridge = BridgeOf(Act.C, Act.Object);
		bool bCarries = false;
		for (int32 Index = 0; Index < Act.C.S.PlayerCount; ++Index)
		{
			bCarries = CarryPlayer(Act.C.S.Of(Index).Player, Bridge) || bCarries;
		}
		if (!bCarries && Act.C.S.bOddStep)
		{
			int16& PressedY = Bridge.Planks[Bridge.Pressed].Y;
			if (PressedY > Bridge.Y)
			{
				--PressedY;
			}
			else
			{
				Bridge.Pressed = 0;
			}
		}
		if (Bridge.Pressed != 0)
		{
			Bend(Bridge);
		}
		int32 X = Bridge.X;
		for (int32 Number = 0; Number <= Bridge.LastPlank; ++Number)
		{
			Act.C.ShowSprite(Act.Mode, 0, Bridge.Sprite, Bridge.Planks[static_cast<std::size_t>(Number)].Y, X);
			X += Bridge.PlankWidth;
		}
		Act.bShown = true;
	}
}
