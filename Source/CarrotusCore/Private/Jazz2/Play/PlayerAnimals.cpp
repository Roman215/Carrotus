#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 HurtBegins = 0x46;
		constexpr int32 SafeAfterHurt = -0xd2;

		/** The bird's poses. */
		namespace Bird
		{
			constexpr int32 DivesShooting = 0x00;
			constexpr int32 FliesShooting = 0x01;
			constexpr int32 Dies = 0x05;
			constexpr int32 Flies = 0x09;
			constexpr int32 IsHurt = 0x0a;
		}

		/** The frog's poses. */
		namespace Frog
		{
			constexpr int32 Falls = 0x00;
			constexpr int32 Dies = 0x01;
			constexpr int32 Sits = 0x02;
			constexpr int32 FromJazz = 0x03;
			constexpr int32 Hangs = 0x04;
			constexpr int32 Rises = 0x05;
			constexpr int32 Lands = 0x06;
			constexpr int32 FromLori = 0x07;
			constexpr int32 TongueAslant = 0x08;
			constexpr int32 TongueAhead = 0x09;
			constexpr int32 TongueUp = 0x0a;
			constexpr int32 FromSpaz = 0x0b;
			constexpr int32 Hops = 0x0c;
		}

		void ThrowBack(FPlayer& P)
		{
			P.SpeedX = P.SpeedX > 0x20000 ? P.Direction * -0x20000 - P.SpeedX / 2 : P.Direction * -0x40000;
		}

		void ShootInFlight(FStepContext& C, FPlayer& P)
		{
			if (std::abs(P.SpeedX) <= 0x20000)
			{
				Show(C, P, Bird::Flies, 6);
				return;
			}
			const bool bDives = P.StickY > 0;
			Show(C, P, bDives ? Bird::DivesShooting : Bird::FliesShooting, 6);
			P.SpeedX = P.SpeedX < 0 ? -0x40000 : 0x40000;
			P.SpeedY = bDives ? 0x40000 : 0;
		}

		void HurtBird(FStepContext& C, FPlayer& P)
		{
			if (P.Dying == HurtBegins)
			{
				P.AnimationHolds = 0;
				ShowOnce(C, P, Bird::IsHurt, 6);
				ThrowBack(P);
				P.CopterTime = 0;
				P.AccelerationY = 0;
				P.SpeedY -= 0x40000;
				--P.Dying;
				return;
			}
			P.Dying = Shows(C, P, Bird::IsHurt) && P.AnimationHolds == 0 ? 0 : P.Dying - 1;
			if (P.Dying < 1)
			{
				P.Invincible = SafeAfterHurt;
				P.Blinking = SafeAfterHurt;
			}
			P.SpeedY += P.SpeedY < 0 ? 0x4000 : 0;
		}

		/** True when the last picture has been seen and the player is to come back or not. */
		bool BirdFalls(FStepContext& C, FPlayer& P, bool bAnew)
		{
			if (!Shows(C, P, Bird::Dies))
			{
				if (bAnew)
				{
					P.AnimationHolds = 0;
				}
				ShowOnce(C, P, Bird::Dies, 6);
				return false;
			}
			return P.AnimationHolds == 0;
		}

		void RestoreBird(FStepContext& C, int32 Index)
		{
			constexpr int32 SafeAfterDeath = -0x15e;
			FPlayer& P = C.Player(Index);
			P.Dying = 0;
			P.Health = C.World.Mode == EGameMode::CaptureTheFlag ? 3 : 5;
			P.Invincible = SafeAfterDeath;
			P.Blinking = SafeAfterDeath;
			PutAllToSleep(C);
			P.BossSong = 0;
			P.bHasBird = false;
			if (C.World.Mode == EGameMode::Battle || C.World.Mode == EGameMode::CaptureTheFlag)
			{
				FindStartOfMany(C, Index);
			}
			else
			{
				P.X = P.HomeX;
				P.Y = P.HomeY;
			}
			P.CameraJumps = 1;
		}

		void EndBird(FStepContext& C, int32 Index)
		{
			const FPlayer& P = C.Player(Index);
			const EGameMode Mode = C.World.Mode;
			if (C.S.LevelEnd != ELevelEnd::NotYet && (Mode == EGameMode::Single || Mode == EGameMode::Cooperative))
			{
				C.S.Exit = ELevelExit::Died;
				C.S.bWaitsForKey = false;
			}
			else if (C.S.LevelEnd == ELevelEnd::NotYet && P.Lives > 0)
			{
				RestoreBird(C, Index);
			}
			else if ((C.S.LevelEnd != ELevelEnd::NotYet || Mode == EGameMode::Single) && C.S.Exit == ELevelExit::None && !C.S.bWaitsForKey)
			{
				C.S.Exit = ELevelExit::Died;
				C.S.bWaitsForKey = true;
			}
		}

		void Croak(FStepContext& C, const FPlayer& P)
		{
			C.S.LastCroak = (C.S.LastCroak + 1) % static_cast<int32>(FrogCroaks.size());
			C.PlaySoundAt(P.X, P.Y, FrogCroaks[static_cast<std::size_t>(C.S.LastCroak)]);
		}

		void BecomeFrog(FStepContext& C, FPlayer& P)
		{
			const int32 From = IsJazz(P.OwnCharacter) ? Frog::FromJazz : P.OwnCharacter == Character::Spaz ? Frog::FromSpaz : Frog::FromLori;
			if (Shows(C, P, From) && P.AnimationHolds == 0)
			{
				ShowStill(C, P, From, LastStepOf(C, Character::Frog, From));
			}
			else
			{
				ShowOnce(C, P, From, 7);
			}
		}

		void KillFrog(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			P.SpeedX = 0;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
			P.SpeedY = std::max(P.SpeedY, 0);
			if (!Shows(C, P, Frog::Dies))
			{
				P.AnimationHolds = 0;
				ShowOnce(C, P, Frog::Dies, 7);
				BeginDeath(C, P);
				return;
			}
			C.S.MusicLoss += C.World.PlayerCount == 1 ? 4 : 0;
			if (P.AnimationHolds == 0)
			{
				C.S.MusicLoss = 0;
				ShowStill(C, P, Frog::Dies, LastStepOf(C, Character::Frog, Frog::Dies));
				EndDeath(C, Index);
			}
		}

		void HurtFrog(FStepContext& C, FPlayer& P)
		{
			P.IdleTime = 0;
			if (P.Dying == HurtBegins)
			{
				P.AnimationHolds = 0;
				ShowOnce(C, P, Frog::Dies, 7);
				P.SpeedX = P.Direction * -0x40000;
				P.SpeedY -= 0x40000;
				--P.Dying;
				return;
			}
			P.Dying = Shows(C, P, Frog::Dies) && P.AnimationHolds == 0 ? 0 : P.Dying - 1;
			if (P.Dying < 1)
			{
				P.Invincible = SafeAfterHurt;
				P.Blinking = SafeAfterHurt;
			}
		}

		void FrogInAir(FStepContext& C, FPlayer& P)
		{
			if (P.SpeedY < -0x20000)
			{
				ShowStill(C, P, Frog::Rises, P.SpeedY < -0x60000 ? 0 : P.SpeedY < -0x40000 ? 1 : 2);
			}
			else
			{
				Show(C, P, P.SpeedY < 0x10000 ? Frog::Hangs : Frog::Falls, 6);
			}
		}

		void FrogOnGround(FStepContext& C, FPlayer& P)
		{
			if (P.WantedSpeedY > 0x40000)
			{
				Croak(C, P);
				ShowOnce(C, P, Frog::Lands, 4);
			}
			else if (P.SinceFire < 0x2a)
			{
				Show(C, P, P.Weapon == 0 ? Frog::TongueUp : P.Weapon == 1 ? Frog::TongueAslant : Frog::TongueAhead, 3);
			}
			else if (P.IdleTime > 0x8c)
			{
				Show(C, P, Frog::Sits, 8);
				if (P.IdleTime > 0x118)
				{
					P.IdleTime = 0;
				}
				if (IsAtStep(P, 5))
				{
					C.PlaySoundAt(P.X, P.Y, 0xd7);
				}
			}
			else if (P.SpeedX == 0)
			{
				if (P.AnimationHolds == 0)
				{
					ShowStill(C, P, Frog::Sits, 0);
				}
			}
			else
			{
				Show(C, P, Frog::Hops, std::max(6 - std::abs(P.SpeedX / Pixel), 1));
				if (IsAtStep(P, 6))
				{
					Croak(C, P);
				}
			}
		}
	}

	void AnimateBird(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		const bool bEnds = C.S.LevelEnd != ELevelEnd::NotYet;
		if (bEnds || P.Health == 0)
		{
			if (BirdFalls(C, P, bEnds))
			{
				EndBird(C, Index);
				ShowStill(C, P, Bird::Dies, LastStepOf(C, Character::Bird, Bird::Dies));
			}
		}
		else if (P.Dying > 0)
		{
			HurtBird(C, P);
		}
		else if (P.bFireHeld)
		{
			ShootInFlight(C, P);
		}
		else
		{
			Show(C, P, Bird::Flies, 6);
		}
		P.Riding = FPlayer::Flies;
		P.Hanging = 0;
	}

	void AnimateFrog(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		P.Dash = 0;
		P.Special = 0;
		P.Hanging = 0;
		P.RunCharge = 0;
		if (P.FrogTime != 0)
		{
			BecomeFrog(C, P);
		}
		else if (P.Health < 1)
		{
			KillFrog(C, Index);
		}
		else if (P.Dying > 0)
		{
			HurtFrog(C, P);
		}
		else if (P.bRoomBelow && P.SpeedY != 0)
		{
			FrogInAir(C, P);
		}
		else
		{
			FrogOnGround(C, P);
		}
	}
}
