#include "Jazz2/Play/FirstArms.h"
#include "Jazz2/Play/FirstWay.h"
#include "Jazz2/Play/Game.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerActions.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 Seekers = 3;
		constexpr int32 Rockets = 4;
		constexpr int32 Tnt = 6;

		bool TakesPress(int32 Weapon)
		{
			return Weapon == Seekers || Weapon == Rockets || Weapon == Tnt;
		}

		void PullTrigger(FPlayer& P)
		{
			P.bFireHeld = true;
			P.SinceFire = -1;
		}

		void JumpFromGround(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			P.bDoubleJumped = false;
			P.SinceJump = 0;
			if (P.Carries >= ObjectMaker::FirstPlayer)
			{
				FPlayer& Other = C.Player(P.Carries - ObjectMaker::FirstPlayer);
				Other.SpeedY = -0x100000;
				Other.Y -= 0x40000;
				Other.Spring = MakerOf(Index);
				Other.SpringStep = C.S.Steps;
				Other.IdleTime = 0;
				Other.AnimationHolds = 0;
				P.Carries = 0x28;
			}
			else if (P.CrouchTime >= 5 && P.SpeedX == 0)
			{
				if (P.Special == 0)
				{
					P.Special = 1;
				}
				P.Spring = 0;
			}
			else if (P.StandsOn == 0 || P.StandsHow != 4)
			{
				PlayJumpSound(C, P);
				P.SpeedY = P.JumpSpeed - std::abs(P.SpeedX) / 4;
				P.Spring = 0;
				if (MovesFirstWay(C, P))
				{
					BeginFirstJump(C, P, true);
				}
			}
		}

		void JumpInAir(FStepContext& C, FPlayer& P)
		{
			if (P.SpeedY == 0 && P.Hanging != 0 && (P.Hanging != Hang::Hook || P.SinceJump > 8))
			{
				PlayJumpSound(C, P);
				P.SpeedY = P.JumpSpeed;
				P.bDoubleJumped = false;
				P.Y -= 0x40000;
				P.Spring = 0;
				if (MovesFirstWay(C, P))
				{
					BeginFirstJump(C, P, false);
				}
			}
			P.SinceJump = 0;
		}
	}

	void Fire(FStepContext& C, FPlayer& P)
	{
		if (P.Swinging != 0 && (P.Input.bJump || P.Input.bFire))
		{
			FObject& Vine = C.Object(P.Swinging);
			Vine.State = 1;
			Vine.Counter = 0x23;
			P.SpeedY -= P.Input.bJump ? 0x80000 : 0;
			P.SpeedY -= P.Input.bFire ? 0x10000 : 0;
			P.Input.bJump = false;
			P.Input.bFire = false;
			P.Swinging = 0;
		}
		else if (!P.Input.bFire || P.Stomp < FPlayer::NoStomp)
		{
			P.bFiredOnce = false;
			P.SinceFire = std::max(P.SinceFire, P.FireDelay - 5);
		}
		else
		{
			const bool bShield = P.Weapon == 0 && P.ShieldTime > 0;
			P.Aim = P.SpeedX == 0 && P.SpeedY == 0 && P.StickY < 0 && !bShield ? 8 : 0;
			if (bShield && P.SinceFire > 7)
			{
				PullTrigger(P);
			}
			else if (FiresFirstWeapon(C.World, P))
			{
				const std::optional<int32> Wait = WaitToFire(C.World, P);
				if (!P.bFiredOnce || (Wait && P.SinceFire >= *Wait))
				{
					PullTrigger(P);
					P.bFiredOnce = true;
				}
			}
			else if (TakesPress(P.Weapon))
			{
				if (!P.bFiredOnce)
				{
					PullTrigger(P);
					P.bFiredOnce = true;
				}
			}
			else if (P.FireDelay <= P.SinceFire)
			{
				PullTrigger(P);
			}
		}
		++P.SinceFire;

		if (!P.Input.bNextWeapon)
		{
			P.bNextWeaponHeld = false;
		}
		else if (!P.bNextWeaponHeld)
		{
			for (int32 Tried = 0; Tried < WeaponCount; ++Tried)
			{
				P.Weapon = (P.Weapon + 1) % WeaponCount;
				if (HasShots(C, P, P.Weapon))
				{
					break;
				}
			}
			P.bNextWeaponHeld = true;
		}
	}

	bool FiresWhileHeld(const FPlayWorld& World, const FPlayer& P)
	{
		// On a vine the key lets go of it.
		if (P.Swinging != 0 || P.Character == Character::Frog)
		{
			return false;
		}
		return P.Character == Character::Bird || (FiresFirstWeapon(World, P) ? P.Weapon != Tnt && WaitToFire(World, P) : !TakesPress(P.Weapon));
	}

	void Jump(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (!P.Input.bJump || P.Helpless != 0)
		{
			if (P.Spring == 0 && P.Weightless == 0 && !P.bUnderWater && !(MovesFirstWay(C, P) && CutFirstJump(C, P)))
			{
				CutRise(P);
			}
			++P.SinceJump;
		}
		else if (P.bUnderWater && MovesFirstWay(C, P))
		{
			// The first game's swim with this key too: Rise does it.
		}
		else if (P.bUnderWater)
		{
			if (P.Y < C.S.WaterLevel + 0x200000)
			{
				PlayJumpSound(C, P);
				P.bUnderWater = false;
				P.SpeedY = P.JumpSpeed - 0x40000;
				P.Spring = 0;
				P.bDoubleJumped = false;
			}
		}
		else if (RidesObject(P))
		{
			P.SinceJump = 0;
		}
		else if (P.SpeedY < 1 || P.SinceJump < 5 || P.SinceJump > 0x1d)
		{
			if (P.Riding == FPlayer::RidesNothing)
			{
				if (!P.bRoomBelow)
				{
					JumpFromGround(C, Index);
				}
				else
				{
					JumpInAir(C, P);
				}
			}
		}
		else if (P.Character != Character::Spaz)
		{
			P.CopterTime = 0x46;
			P.SinceJump = 0x1e;
		}
		else if (!P.bDoubleJumped)
		{
			P.SpeedX = 0;
			P.SpeedY = -0x80000;
			P.Y -= 0x40000;
			P.Spring = 0;
			P.bDoubleJumped = true;
			C.PlaySoundAt(P.X, P.Y, 0xb1);
		}
	}

	void Rise(FStepContext& C, FPlayer& P)
	{
		constexpr int32 EarSound = 0x6e;
		constexpr int32 EarVolume = 0x19;
		constexpr int32 EarRate = 32000;
		const int32 Stick = P.Input.Y;
		const bool bRuns = P.RunCharge != 0;
		const int32 Most = bRuns ? 0x40000 : 0x20000;
		if (P.bUnderWater && MovesFirstWay(C, P))
		{
			P.AccelerationY = 0;
			if (P.Helpless == 0 && SwimFirstWay(C, P))
			{
				PlayJumpSound(C, P);
				P.bUnderWater = false;
				P.Spring = 0;
				P.bDoubleJumped = false;
			}
		}
		else if (P.bUnderWater)
		{
			P.AccelerationY = Stick * (bRuns ? 0x4000 : 0x2000);
			P.SpeedY = Stick == 0 ? std::min(P.SpeedY, 0x20000) : std::clamp(P.SpeedY, -Most, Most);
		}
		else if (P.Riding == FPlayer::RidesNothing)
		{
			if (P.CopterTime < 1)
			{
				P.AccelerationY = 0;
				return;
			}
			--P.CopterTime;
			P.SoundPlace = C.PlayLastingSoundAt(P.X, P.Y, EarSound, EarVolume, EarRate, P.SoundPlace);
			P.AccelerationY = P.SpeedY < 0 ? 0x6000 : 0x200;
			P.SpeedY = std::min(P.SpeedY, 0x10000);
		}
		else if (P.Riding == FPlayer::RidesAirboard)
		{
			if (Stick == 0)
			{
				P.AccelerationY = -0x1c00;
				P.SpeedY = std::min(P.SpeedY, 0x10000);
			}
			else
			{
				P.AccelerationY = Stick * (bRuns ? 0xc000 : 0x8000) - (P.SpeedY < 0 ? 0x4000 : 0);
				P.SpeedY = std::clamp(P.SpeedY, -Most, Most);
			}
			P.Stomp = FPlayer::NoStomp;
		}
		else
		{
			if (Stick == 0)
			{
				P.AccelerationY = P.SpeedY < 0 ? -0x2000 : -0x1000;
			}
			else
			{
				P.SpeedY = Stick * (bRuns ? 0x20000 : 0x10000);
				P.AccelerationY -= P.SpeedY < 0 ? 0x4000 : 0;
			}
			P.Stomp = FPlayer::NoStomp;
		}
	}
}
