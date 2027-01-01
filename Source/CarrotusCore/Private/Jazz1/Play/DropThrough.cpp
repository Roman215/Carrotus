#include "Jazz1/Play/DropThrough.h"

#include "Jazz1/Play/Contacts.h"

#include <algorithm>
#include <optional>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 Feet = 0x1f;
		/** Heads and ears never meet a floor, as anybody sees who walks below a low one. */
		constexpr int32 Head = 6;
		constexpr int32 BodyRows = Feet - Head;
		/** A drop is over in the second step in which nothing is there any more. */
		constexpr uint8 DropLasts = 2;
		constexpr int16 NotFromPlatform = -1;

		/** How far down the player has to get before what they stand on lets go of them. */
		int32 RowsToFall(const FPlayer& Player)
		{
			constexpr int32 ThroughPlatform = 0x23;
			constexpr int32 ThroughBridge = 0x10;
			constexpr int32 ToFloor = 4;
			return Player.bOnPlatform ? ThroughPlatform : Player.bOnBridge ? ThroughBridge : ToFloor;
		}

		/** The row of tiles below the last floor on the way to the next place with room for a body; nothing where there is none, or something else in the way. */
		std::optional<uint8> FindWayDown(const FPlayContext& C)
		{
			constexpr int32 LowestRow = LevelRows * 32;
			const FPlayer& Player = C.S.Player;
			const bool bCarried = Player.bOnPlatform || Player.bOnBridge;
			uint8 RowBelow = 0;
			int32 Needed = RowsToFall(Player);
			for (int32 Y = Player.Y + Feet; Y < LowestRow && Needed > 0; ++Y)
			{
				--Needed;
				// Guests stand with broader feet than Jazz, who takes them down his way.
				for (int32 Column = Player.Column + 1; Column <= Player.Column + 6; ++Column)
				{
					const bool bIsInWay = Column >= Player.Column + 3 && Column <= Player.Column + 5;
					if (C.IsFree(Y, Column) || (!bIsInWay && RowBelow != 0))
					{
						continue;
					}
					if (C.IsFloorAt(Y, Column))
					{
						RowBelow = static_cast<uint8>((Y >> 5) + 1);
						Needed = std::max(Needed, BodyRows);
					}
					else if (bIsInWay)
					{
						return std::nullopt;
					}
				}
			}
			return bCarried || RowBelow != 0 ? std::optional(RowBelow) : std::nullopt;
		}

		bool IsWithinFloor(const FPlayContext& C)
		{
			constexpr int32 Cell = 4;
			const FPlayer& Player = C.S.Player;
			for (int32 Y = Player.Y + Head; Y <= Player.Y + Feet + 1; Y += Cell)
			{
				for (int32 Column = Player.Column; Column < Player.Column + 8; ++Column)
				{
					if (!C.IsFree(Y, Column) && C.IsFreeToPlayer(Y, Column))
					{
						return true;
					}
				}
			}
			return false;
		}
	}

	void DropThrough(FPlayContext& C)
	{
		if (!C.World.bDropsThrough)
		{
			return;
		}
		FPlayer& Player = C.S.Player;
		const bool bJumps = (C.S.KeysDown & PlayKey::Jump) != 0;
		Player.bJumpKept = bJumps && (Player.bJumpKept || Player.SpeedY < 0);
		// Who walks down a slope is off the ground every other step, and can jump all the same.
		const bool bInAir = Player.bCanFall && Player.bClearBelow;
		if (!bJumps || Player.bJumpKept || (C.S.KeysDown & PlayKey::Down) == 0 || bInAir || Player.Flying != 0)
		{
			return;
		}
		const std::optional<uint8> RowBelow = FindWayDown(C);
		if (!RowBelow)
		{
			return;
		}
		C.S.KeysDown &= ~uint32{PlayKey::Jump};
		Player.DropTime = DropLasts;
		Player.DropRow = *RowBelow;
		Player.PlatformObject = Player.bOnPlatform ? Player.PlatformObject : NotFromPlatform;
		Player.bOnPlatform = false;
		Player.bOnBridge = false;
		Player.JumpLeft = 0;
		Player.SpeedY = 1;
		Player.IdleTime = 0;
		FeelGround(C);
	}

	void StepDrop(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		if (Player.DropTime == 0)
		{
			return;
		}
		// Whoever has come to stand or is thrown up again has done with it, though a floor may still be at their ears.
		const bool bEnds = !Player.bCanFall || Player.SpeedY < 0;
		Player.DropTime = bEnds ? uint8{0} : IsWithinFloor(C) ? DropLasts : static_cast<uint8>(Player.DropTime - 1);
	}

	bool IsDroppedThrough(FPlayer& Player)
	{
		if (Player.DropTime == 0)
		{
			return false;
		}
		Player.DropTime = DropLasts;
		return true;
	}
}
