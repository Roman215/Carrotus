#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerActions.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		void ControlBird(FPlayer& P)
		{
			const FPlayerInput& Input = P.Input;
			if (Input.X == 0)
			{
				P.AccelerationX = 0;
				P.SpeedX = Slowed(P.SpeedX, 0x1000);
			}
			else if (Input.X < 0 ? P.AccelerationX >= -0x1fff : P.AccelerationX <= 0x1fff)
			{
				P.AccelerationX += Input.X < 0 ? -0x800 : 0x800;
			}
			Turn(P);
			P.bFireHeld = Input.bFire;
			if (!Input.bFire)
			{
				++P.SinceFire;
			}
			else if (P.SinceFire > 5)
			{
				P.SinceFire = 0;
			}
			P.Stomp = FPlayer::NoStomp;
			const bool bRuns = P.RunCharge != 0;
			if (Input.bJump)
			{
				P.SpeedY = bRuns ? -0x20000 : -0x10000;
				P.SinceJump = 0;
			}
			else
			{
				P.AccelerationY = bRuns ? (Input.Y + 1) * 0x400 : (Input.Y + 2) * 0x200;
				P.SpeedY += P.AccelerationY;
				++P.SinceJump;
			}
			P.StickX = Input.X;
			P.StickY = Input.Y;
		}

		void ControlFrog(FStepContext& C, FPlayer& P)
		{
			const FPlayerInput& Input = P.Input;
			if (P.FrogTime != 0)
			{
				--P.FrogTime;
			}
			if (P.Helpless > 0)
			{
				--P.Helpless;
			}
			P.Stomp = 100;
			if (!Input.bFire || P.SinceFire < P.FireDelay || P.bRoomBelow || P.bFireHeld)
			{
				++P.SinceFire;
				if (!Input.bFire)
				{
					P.bFireHeld = false;
				}
			}
			else
			{
				// The tongue goes where the stick points, and the direction is kept where the weapon is.
				P.bFireHeld = true;
				C.PlaySoundAt(P.X, P.Y, 0xde);
				P.Weapon = Input.Y >= 0 ? 2 : Input.X == 0 ? 0 : 1;
				P.SinceFire = 0;
			}
			if (P.SinceFire < 0x45 || P.Dying != 0 || Input.X == 0)
			{
				P.AccelerationX = 0;
				P.SpeedX = Slowed(P.SpeedX, 16000);
			}
			else
			{
				P.AccelerationX = Input.X < 0 ? -12000 : 12000;
			}
			Turn(P);
			if (!Input.bJump)
			{
				if (P.Spring == 0 && P.Weightless == 0)
				{
					CutRise(P);
				}
				++P.SinceJump;
			}
			else if (!P.bRoomBelow)
			{
				P.bDoubleJumped = false;
				C.PlaySoundAt(P.X, P.Y, 0x7d, JumpSoundVolume);
				C.S.LastCroak = (C.S.LastCroak + 1) % static_cast<int32>(FrogCroaks.size());
				C.PlaySoundAt(P.X, P.Y, FrogCroaks[static_cast<std::size_t>(C.S.LastCroak)]);
				if ((C.Random() & 1) != 0)
				{
					C.PlaySoundAt(P.X, P.Y, 0xd7);
				}
				P.SinceJump = 0;
				P.SpeedY = P.JumpSpeed - std::abs(P.SpeedX) / 4;
				P.Spring = 0;
			}
			P.IdleTime = Input.X == 0 && Input.Y == 0 && !Input.bJump && !Input.bFire ? P.IdleTime + 1 : 0;
		}
	}

	void ControlAnimal(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.Character == Character::Bird)
		{
			ControlBird(P);
		}
		else
		{
			ControlFrog(C, P);
		}
	}
}
