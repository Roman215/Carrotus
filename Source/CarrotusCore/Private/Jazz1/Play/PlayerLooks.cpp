#include "Jazz1/Play/Player.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint16 FiringLook = 8;
		constexpr int16 RunSpeed = 6;

		bool IsDown(const FPlayContext& C, uint16 Key)
		{
			return (C.S.KeysDown & Key) != 0;
		}

		/** Moves come in pairs, left before right. */
		uint8 Facing(bool bRight, uint8 LeftMove)
		{
			return static_cast<uint8>(LeftMove + (bRight ? 1 : 0));
		}

		/** Walks against a wall, at first in place, then leaning on it. */
		uint8 PushWall(FPlayContext& C, bool bRight)
		{
			constexpr uint16 LeansAfter = 0x34;
			constexpr uint16 SoundEvery = 0x3f;
			FPlayer& Player = C.S.Player;
			const int32 Front = Player.Column + (bRight ? 8 : 0);
			uint8 Move = bRight ? 1 : 0;
			if (C.IsFree(Player.Y + 8, Front) || C.IsFree(Player.Y + 0x12, Front))
			{
				return Move;
			}
			if (Player.WallTime > LeansAfter)
			{
				Move = Facing(bRight, 0x0e);
			}
			++Player.WallTime;
			if ((Player.WallTime & SoundEvery) == LeansAfter && !C.ShowsGuest())
			{
				C.PlaySoundAt(PlaceOfSide(Player.bFacesRight), C.World.Level.PushSound);
			}
			return Move;
		}

		uint8 Walk(FPlayContext& C, bool bRight)
		{
			constexpr int32 WalkSpeed = 4;
			const int32 Along = bRight ? C.S.Player.SpeedX : -C.S.Player.SpeedX;
			if (Along == 0)
			{
				return PushWall(C, bRight);
			}
			if (Along < 0)
			{
				// Still sliding the other way.
				return Facing(!bRight, C.World.Level.Physics == 1 ? 0x10 : 0x20);
			}
			return Along < WalkSpeed ? (bRight ? 1 : 0) : Facing(bRight, 0x1c);
		}

		/** Weapons that go on by themselves stay raised as long as the key is held. */
		bool GoesOnFiring(const FPlayContext& C)
		{
			return C.S.Player.bFiring && C.FiresForGuest() && C.Guest->WaitToFire(C.S.Player);
		}

		uint8 LookUpOrDown(const FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			if (Player.LookOffset < 0)
			{
				return 0x18;
			}
			return C.S.Step < Player.FireStep + FiringLook || GoesOnFiring(C) ? Facing(Player.bFacesRight, 8) : uint8{0x19};
		}

		uint8 Leap(const FPlayer& Player)
		{
			if (!Player.bJumping)
			{
				// Thrown up by a spring.
				return Player.bFacesRight ? 0x24 : 0x25;
			}
			if (static_cast<uint16>(Player.JumpLook) < 3)
			{
				return Facing(Player.bFacesRight, 4);
			}
			return Facing(Player.bFacesRight, Player.FastFeet == 0 ? 2 : 0x1c);
		}

		uint8 Stand(const FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			const uint16 Step = C.S.Step;
			if (Player.bIdles)
			{
				return Player.IdleAnimation;
			}
			if ((Step < Player.FireStep + FiringLook && Player.FireStep < Step) || GoesOnFiring(C))
			{
				return Facing(Player.bFacesRight, PlayerMove::FireLeft);
			}
			if (Player.SpeedX != 0)
			{
				return Facing(Player.SpeedX > 0, C.World.Level.Physics == 1 ? 0x10 : 0x22);
			}
			return Facing(Player.bFacesRight, IsOnEdge(Player) ? 0x16 : 0x12);
		}

		/** No key to the side is down, or there is no ground to run on. */
		uint8 Rest(const FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			if (Player.bSwimJump)
			{
				return Facing(Player.bFacesRight, 0x1a);
			}
			if (Player.SpeedX == 0 && Player.LookOffset != 0)
			{
				return LookUpOrDown(C);
			}
			if (Player.SpeedY < 0 && Player.bCanFall)
			{
				return Leap(Player);
			}
			if (Player.bCrouches)
			{
				return Facing(Player.bFacesRight, 8);
			}
			if (Player.bCanFall && Player.bHighAbove)
			{
				return Facing(Player.bFacesRight, Magnitude(Player.SpeedX) < RunSpeed ? 0x0a : 0x1c);
			}
			return Stand(C);
		}

		uint8 FindMove(FPlayContext& C)
		{
			const FPlayer& Player = C.S.Player;
			if (Player.bThrown && Player.Flying == 0)
			{
				return Facing(Player.bThrownRight, 0x0c);
			}
			if (C.IsInWater())
			{
				return Facing(Player.bFacesRight, 0x1a);
			}
			if (Player.Flying == LastingEffect)
			{
				return Facing(Player.bThrown ? Player.bThrownRight : Player.bFacesRight, 0x10);
			}
			const bool bLeft = IsDown(C, PlayKey::Left);
			const bool bRight = IsDown(C, PlayKey::Right);
			if (!Player.bHighAbove && ((bRight && !bLeft) || C.S.Stick.X == 1))
			{
				return Walk(C, true);
			}
			if (!Player.bHighAbove && ((bLeft && !bRight) || C.S.Stick.X == -1))
			{
				return Walk(C, false);
			}
			return Rest(C);
		}
	}

	bool IsOnEdge(const FPlayer& Player)
	{
		if (Player.bOnBridge)
		{
			return false;
		}
		if (Player.bOnPlatform)
		{
			return Player.bFacesRight ? Player.PlatformEdge >= 1 : Player.PlatformEdge < 0;
		}
		return Player.bFacesRight ? Player.bRightEdgeFree : Player.bLeftEdgeFree;
	}

	void ChooseAnimation(FPlayContext& C)
	{
		FPlayer& Player = C.S.Player;
		if (C.S.bOddStep || Player.bFiredNow)
		{
			Player.Animation = Player.Animations[FindMove(C)];
		}
	}
}
