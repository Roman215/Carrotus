#include "Jazz1/Play/Player.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 Falls = 0x3c;

		bool IsDown(const FPlayContext& C, uint16 Key)
		{
			return (C.S.KeysDown & Key) != 0;
		}

		/** Who stands about long enough starts to fidget. */
		void Idle(FPlayContext& C)
		{
			constexpr uint16 Fidgets = 0x7fff;
			constexpr uint16 LastFidget = 0x81ff;
			FPlayer& Player = C.S.Player;
			if (Player.Flying != 0 || Player.bSwimJump || Player.IdleTime < C.World.Level.IdleLimit)
			{
				++Player.IdleTime;
				return;
			}
			if (Player.IdleTime < Fidgets)
			{
				Player.IdleTime = Fidgets;
				Player.Frame = 0;
				Player.IdleAnimation = PlayerMove::IdleLong;
				if (!C.ShowsGuest())
				{
					C.PlaySound(C.World.Level.IdleSound);
				}
			}
			else if (++Player.IdleTime > LastFidget)
			{
				Player.Frame = 0;
				Player.IdleTime = 0;
			}
			Player.bIdles = true;
		}

		/** One step towards the speed of what pushes; against it, only every eighth step counts. */
		int16 Pushed(const FPlayContext& C, int16 Speed, int16 Push, bool bResists)
		{
			if (Push == 0)
			{
				return Speed;
			}
			const int32 Way = Push > 0 ? 1 : -1;
			const bool bGains = bResists ? (C.S.Step & 7) == 0 : Speed * Way < Push * Way;
			return static_cast<int16>(Speed + (bGains ? Way : 0));
		}

		void BePushed(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const FStick& Stick = C.S.Stick;
			if (!Player.bPushed)
			{
				return;
			}
			if (Player.PushTakesOver != 0)
			{
				Player.SpeedX = Player.PushX;
				Player.SpeedY = Player.PushY;
				return;
			}
			const bool bResistsX = Player.PushX > 0 ? IsDown(C, PlayKey::Left) || Stick.X == -1 : IsDown(C, PlayKey::Right) || Stick.X == 1;
			const bool bResistsY = Player.PushY > 0 ? IsDown(C, PlayKey::Up) || Stick.Y == -1 : IsDown(C, PlayKey::Down) || Stick.Y == 1;
			Player.SpeedX = Pushed(C, Player.SpeedX, Player.PushX, bResistsX);
			Player.SpeedY = Pushed(C, Player.SpeedY, Player.PushY, bResistsY);
		}

		int32 ColumnOf(const FPlayer& Player)
		{
			return static_cast<uint16>(Player.X) >> 2;
		}

		/** The ground rises: up it goes with the player, as far as they walked. */
		void ClimbSlope(FPlayContext& C, int32 FootColumn)
		{
			constexpr int16 UphillSpeed = 5;
			FPlayer& Player = C.S.Player;
			const int16 Speed = Magnitude(Player.SpeedX);
			if (Player.Flying != LastingEffect || C.IsFree(Player.Y - Speed - 1, FootColumn) || Player.bInWall)
			{
				Player.Y = static_cast<int16>(Player.Y - Speed);
			}
			Player.Y = std::max(Player.Y, int16{0});
			if (Player.FastFeet == 0)
			{
				Player.SpeedX = std::clamp(Player.SpeedX, static_cast<int16>(-UphillSpeed), UphillSpeed);
			}
		}

		void MoveSideways(FPlayContext& C)
		{
			constexpr int16 LastX = LevelColumns * 32 - 32;
			FPlayer& Player = C.S.Player;
			if (Player.SpeedX == 0)
			{
				return;
			}
			const bool bRight = Player.SpeedX > 0;
			if (!bRight && Player.X < 1)
			{
				Player.SpeedX = 0;
			}
			const int32 Front = ColumnOf(Player) + (bRight ? 8 : 0);
			if (!C.IsFreeToPlayer(Player.Y + 6, Front) && !C.IsFreeToPlayer(Player.Y + 0x12, Front))
			{
				Player.SpeedX = 0;
				return;
			}
			Player.SpeedX = LimitSideways(C.Pace(), Player, Player.SpeedX);
			Player.X = static_cast<int16>(Player.X + Player.SpeedX);
			const int32 Foot = ColumnOf(Player) + (bRight ? 7 : 0);
			const int32 Speed = Magnitude(Player.SpeedX);
			if (!C.IsFreeToPlayer(Player.Y + 0x1e, Foot))
			{
				ClimbSlope(C, Foot);
			}
			else if (Player.JumpLeft >= 0 && Player.Flying == 0 && !C.IsFreeToPlayer(Player.Y + 0x20 + Speed, ColumnOf(Player) + (bRight ? 3 : 4)))
			{
				// The ground falls away: down with it.
				const int32 Heel = ColumnOf(Player) + (bRight ? 4 : 3);
				for (int32 Left = Speed; Left > 0 && C.IsFreeToPlayer(Player.Y + 0x20, Heel); --Left)
				{
					++Player.Y;
				}
			}
			Player.X = std::clamp(Player.X, int16{0}, LastX);
		}

		void Rise(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			if (!Player.bCanRise)
			{
				Player.JumpLeft = 0;
				Player.SpeedY = 0;
				return;
			}
			Player.SpeedY = LimitRise(Player, Player.SpeedY);
			if (Player.bInWall)
			{
				Player.Y = static_cast<int16>(Player.Y + Player.SpeedY);
			}
			else
			{
				// One pixel more than the speed says, both up and down.
				for (int32 Left = -Player.SpeedY; Left >= 0; --Left)
				{
					--Player.Y;
					if (Player.Y <= 0 || (!C.IsFree(Player.Y - 1, ColumnOf(Player) + 3) && !C.IsFree(Player.Y - 1, ColumnOf(Player) + 6)))
					{
						Player.SpeedY = 0;
						break;
					}
				}
			}
			if (Player.Y < -1)
			{
				Player.Y = -1;
				Player.JumpLeft = 0;
				Player.SpeedY = 0;
			}
		}

		void Fall(FPlayContext& C)
		{
			constexpr int16 Bottom = 0x7df;
			FPlayer& Player = C.S.Player;
			if (!Player.bCanFall)
			{
				Player.bThrown = false;
				Player.SpeedY = 0;
				return;
			}
			Player.SpeedY = LimitFall(Player, Player.SpeedY);
			for (int32 Left = Player.SpeedY; Left >= 0; --Left)
			{
				++Player.Y;
				if (!C.IsFreeToPlayer(Player.Y + 0x20, ColumnOf(Player) + 3) && !C.IsFreeToPlayer(Player.Y + 0x20, ColumnOf(Player) + 6))
				{
					Player.SpeedY = 0;
					break;
				}
			}
			if (Player.Y > Bottom && Player.Dying == 0)
			{
				Player.Dying = Falls;
				Player.DeathFrame = 0;
			}
		}

		void CarrySideways(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			const int32 Way = Player.PlatformMoveX > 0 ? 1 : -1;
			for (int32 Left = Magnitude(Player.PlatformMoveX); Left > 0; --Left)
			{
				const int32 Front = Player.Column + (Way > 0 ? 8 : 1);
				if (C.IsFree(Player.Y + 8, Front) && C.IsFree(Player.Y + 0x12, Front))
				{
					Player.X = static_cast<int16>(Player.X + Way);
					Player.Column = static_cast<int16>(ColumnOf(Player));
				}
			}
		}

		void CarryUp(FPlayContext& C)
		{
			FPlayer& Player = C.S.Player;
			Player.Y = static_cast<int16>(Player.Y + Player.PlatformMoveY);
			if (C.IsFree(Player.Y + 3, Player.Column + 2) && C.IsFree(Player.Y + 3, Player.Column + 6))
			{
				return;
			}
			// Squeezed against the ceiling: off it goes with them, unhurt but for the cry.
			Player.JumpLook = 10;
			Player.SpeedX = Player.bFacesRight ? -4 : 4;
			Player.JumpLeft = -1;
			Player.bJumping = false;
			Player.Y = static_cast<int16>(Player.Y + 0x0d);
			if (!C.GuestSays(EGuestWord::Hurt))
			{
				C.PlaySound(C.World.Level.HurtSound);
			}
		}
	}

	void MovePlayer(FPlayContext& C)
	{
		constexpr int16 JumpOfTheDead = 4;
		FPlayer& Player = C.S.Player;
		Idle(C);
		BePushed(C);
		MoveSideways(C);
		if (Player.Dying != 0)
		{
			Player.SpeedX = 0;
			Player.SpeedY = 0;
			Player.JumpLeft = JumpOfTheDead;
		}
		ChangeFall(C.Pace(), Player, IsDown(C, PlayKey::Down) || C.S.Stick.Y == 1);
		if (Player.SpeedY < 0)
		{
			Rise(C);
		}
		else if (Player.SpeedY > 0)
		{
			Fall(C);
		}
		Player.Column = static_cast<int16>(ColumnOf(Player));
	}

	void CarryPlayer(FPlayContext& C)
	{
		constexpr int16 LowestCarried = 0x7ff;
		FPlayer& Player = C.S.Player;
		if (!Player.bOnPlatform)
		{
			return;
		}
		CarrySideways(C);
		if (Player.PlatformMoveY < 0 && Player.Y > 0)
		{
			CarryUp(C);
		}
		for (int32 Left = Player.PlatformMoveY; Left > 0; --Left)
		{
			if (Player.Y < LowestCarried && C.IsFree(Player.Y + 0x1f, Player.Column + 2) && C.IsFree(Player.Y + 0x1f, Player.Column + 6))
			{
				++Player.Y;
			}
		}
	}
}
