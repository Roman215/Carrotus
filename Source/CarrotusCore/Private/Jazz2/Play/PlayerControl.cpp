#include "Jazz2/Play/FirstWay.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerActions.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		void ThawPlayer(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			if (!P.Input.bFire)
			{
				P.bFireHeld = false;
			}
			else if (!P.bFireHeld)
			{
				if (P.Frozen < 9)
				{
					P.Frozen = 0;
					AddIceShards(C, MakerOf(Index), EShards::Some);
				}
				else
				{
					P.Frozen -= 8;
				}
			}
			P.AccelerationX = 0;
			P.SpeedX = P.SpeedX * 0x1f / 32;
		}

		/** Takes the keys from a player who is dying, on a pole, in a warp or has finished. */
		void HoldBack(FStepContext& C, FPlayer& P)
		{
			bool bHeld = P.Dying != 0 || P.Warping > 0;
			--P.HPoleTime;
			--P.VPoleTime;
			bHeld |= P.HPoleTime > -10 || P.VPoleTime > -10;
			if (P.Finished != 0 || C.S.LevelEnd != ELevelEnd::NotYet || P.Lives < 0)
			{
				bHeld = true;
				P.Invincible = -1;
			}
			if (C.S.bWaitsForKey && (P.Input.bJump || P.Input.bFire))
			{
				C.S.bWaitsForKey = false;
			}
			if (C.World.Mode != EGameMode::Single && P.Input.bFire && C.EventAt(TileOf(P.X), TileOf(P.Y)) == Event::NoFire)
			{
				P.Input.bFire = false;
			}
			if (C.World.Mode == EGameMode::Race)
			{
				constexpr int32 RaceStarts = 350;
				const int32 Now = C.S.Steps;
				if (Now == RaceStarts - 210 || Now == RaceStarts - 140 || Now == RaceStarts - 70)
				{
					C.PlaySoundAt(0, 0, 0x44);
				}
				bHeld |= Now < RaceStarts;
				if (Now == RaceStarts)
				{
					P.LapStart = RaceStarts;
					C.PlaySoundAt(0, 0, 0x43);
				}
			}
			if (P.Special > 10 || bHeld)
			{
				const bool bNextWeapon = P.Input.bNextWeapon;
				P.Input = {};
				P.Input.bNextWeapon = bNextWeapon;
				P.SinceFire = 800;
			}
		}

		void ChangeInput(FStepContext& C, FPlayer& P)
		{
			FPlayerInput& Input = P.Input;
			if (P.ReversedTime > 0)
			{
				Input.X = static_cast<int8>(-Input.X);
				Input.Y = static_cast<int8>(-Input.Y);
				if (++P.SinceReversed == P.ReversedTime)
				{
					P.SinceReversed = 0;
					P.ReversedTime = 0;
				}
				P.IdleTime = 0;
				Input.bRun = false;
			}
			if (RidesObject(P) && RiddenBy(C, P).Number == Thing::Cheshire2)
			{
				Input.X = 0;
				Input.Y = 0;
			}
			if (P.Carries != 0)
			{
				if (P.Carries >= ObjectMaker::FirstPlayer)
				{
					Input.X = 0;
					Input.Y = 0;
				}
				if (P.Carries < 0x46)
				{
					--P.Carries;
					if (P.Carries == 0x20 || !Input.bJump)
					{
						P.SpeedY = -0x60000;
						P.Y -= Pixel;
						P.Spring = P.Carries;
						P.SpringStep = C.S.Steps;
					}
					if (!Input.bJump)
					{
						P.Carries = 0;
					}
					else
					{
						Input.bJump = false;
					}
				}
			}
			if (P.TouchedObject != 0)
			{
				const EBehaviour Touched = C.Object(P.TouchedObject).Behaviour;
				if (Touched == EBehaviour::Crate || Touched == EBehaviour::BigRock)
				{
					Input.bFire = false;
				}
			}
			if (P.BossSong < 0)
			{
				P.Invincible = -0x46;
			}
		}

		void SteerAirboard(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Turned = 0x0e;
			const int32 Speed = std::abs(P.SpeedX) / Pixel;
			const int32 Rate = P.bRoomBelow ? std::min((P.bHighUp ? 0x40 : 0) + 18000, 26000) : 18000;
			P.SoundPlace = C.PlayLastingSoundAt(P.X, P.Y, 0x3f, std::min(Speed + 8, 0x30), Rate, P.SoundPlace);
			if (P.BoardTurn == 2)
			{
				C.PlaySoundAt(P.X, P.Y, 0x41, 100, 0x4099);
			}
			if (P.BoardTurn == 0x0c)
			{
				C.PlaySoundAt(P.X, P.Y, 0x40, std::min(Speed + 0x20, 0x30), 0x4099);
			}
			const int32 Stick = P.Input.X;
			if (Stick == 0)
			{
				P.AccelerationX = 0;
				P.SpeedX = P.SpeedX * 0x1f / 32;
			}
			else
			{
				P.AccelerationX = Stick * 0x2000;
			}
			if (P.BoardTurn < Turned && --P.BoardTurn < 1)
			{
				P.BoardTurn = Turned;
				P.Direction = Stick == 0 ? static_cast<int8>(-P.Direction) : Stick < 0 ? int8{-1} : int8{1};
			}
			if (Stick * P.Direction < 0 && P.BoardTurn == Turned)
			{
				P.BoardTurn = Turned - 1;
			}
		}

		void SteerOnGround(FStepContext& C, FPlayer& P)
		{
			if (P.Dash < 0 || P.Helpless != 0)
			{
				return;
			}
			const int32 Stick = P.Input.X;
			if (Stick != 0)
			{
				P.Dash = 0;
			}
			if (MovesFirstWay(C, P) && P.Dying == 0 && P.Hanging == 0)
			{
				SteerFirstWay(C, P);
				return;
			}
			if (Stick != 0)
			{
				if (P.Dying == 0)
				{
					P.AccelerationX = Stick * (P.RunCharge == 0 ? 12000 : 24000);
				}
				return;
			}
			P.AccelerationX = 0;
			P.SpeedX = P.Hanging != 0 ? 0 : Slowed(P.SpeedX, P.RunCharge == 0 ? 8000 : 28000);
		}

		void SteerUnderWater(FStepContext& C, FPlayer& P)
		{
			P.Stomp = FPlayer::NoStomp;
			P.Dash = 0;
			P.SinceRun = 0;
			P.IdleTime = 0;
			if (MovesFirstWay(C, P) && P.Dying == 0)
			{
				SteerFirstWay(C, P);
				return;
			}
			const int32 Stick = P.Input.X;
			if (Stick == 0)
			{
				P.AccelerationX = 0;
				P.SpeedX = P.SpeedX * 0x1f / 32;
				return;
			}
			const int32 Most = P.RunCharge == 0 ? 0x20000 : 0x40000;
			P.AccelerationX = Stick * 0x1000;
			P.SpeedX = Stick < 0 ? std::max(P.SpeedX, -Most) : std::min(P.SpeedX, Most);
		}

		void SteerOnObject(FStepContext& C, FPlayer& P)
		{
			FObject& Ridden = RiddenBy(C, P);
			if (Ridden.Behaviour == EBehaviour::Copter)
			{
				const int32 Stick = P.Input.X;
				if (Stick == 0)
				{
					P.AccelerationX = 0;
					P.SpeedX = P.SpeedX * 7 / 8;
					return;
				}
				// To the left it is at full speed at once, to the right it has to gather it.
				P.AccelerationX = Stick * 0x1000;
				P.SpeedX = std::min(P.SpeedX, Stick < 0 ? -0x40000 : 0x40000);
			}
			else if (Ridden.Behaviour == EBehaviour::Cheshire2)
			{
				if (!P.bRoomAbove)
				{
					Ridden.State = 0x11;
					P.Riding = FPlayer::RidesNothing;
					return;
				}
				P.SpeedX = Ridden.X - P.X;
				const int32 Down = Ridden.Y + (0x280000 - P.Y);
				P.SpeedY = Down - (Down < 1 ? 0x2000 : 0x6000);
				P.AccelerationX = 0;
				P.AccelerationY = 0;
			}
		}

		void Steer(FStepContext& C, FPlayer& P)
		{
			if (P.Hanging == Hang::Hook)
			{
				P.AccelerationX = 0;
				P.SpeedX = 0;
				Turn(P);
				P.Input.X = 0;
			}
			if (P.Riding == FPlayer::RidesAirboard && P.Helpless == 0 && P.VPoleTime < 0 && P.HPoleTime < 0)
			{
				SteerAirboard(C, P);
			}
			else if (RidesObject(P))
			{
				SteerOnObject(C, P);
			}
			else if (P.bUnderWater)
			{
				SteerUnderWater(C, P);
			}
			else
			{
				SteerOnGround(C, P);
			}
			if (P.BoardTurn == 0)
			{
				Turn(P);
			}
			++P.SinceStomp;
		}

		/** Nothing goes on that the player began. */
		void LetGo(FStepContext& C, FPlayer& P)
		{
			P.Stomp = FPlayer::NoStomp;
			++P.SinceRun;
			++P.SinceFire;
			P.bFireHeld = false;
			P.Spring = 0;
			P.Dash = 0;
			if (RidesObject(P))
			{
				if (FObject& Ridden = RiddenBy(C, P); Ridden.Behaviour == EBehaviour::Copter)
				{
					Ridden.State = 0x11;
				}
				P.Riding = FPlayer::RidesNothing;
			}
			P.IdleTime = 0;
			P.StickX = 0;
			P.StickY = 0;
			if (P.RunCharge > 0)
			{
				P.RunCharge = std::max(P.RunCharge - 4, 0);
			}
		}

		void Stomp(FPlayer& P)
		{
			constexpr int32 MayStomp = 0x78;
			if (P.Hanging != 0 || P.Swinging != 0)
			{
				P.Stomp = FPlayer::NoStomp;
			}
			else if (P.bRoomBelow && P.Input.Y > 0 && P.Stomp >= MayStomp)
			{
				P.Stomp = 0;
				P.CopterTime = 0;
			}
			if (P.Input.Y < 1 && P.bRoomBelow && P.Stomp >= FPlayer::NoStomp)
			{
				P.Stomp = MayStomp;
			}
			if (P.Stomp < 0x29 || P.Stomp >= FPlayer::NoStomp)
			{
				++P.Stomp;
			}
			if (P.Stomp < FPlayer::NoStomp)
			{
				P.SinceStomp = 0;
				P.CrouchTime = 0;
			}
		}

		/** Holding the run key makes faster; tapping it on the spot winds up a dash. */
		void Run(FStepContext& C, FPlayer& P)
		{
			if (!P.Input.bRun)
			{
				if (P.RunCharge > 0)
				{
					P.RunCharge = std::max(P.RunCharge - 2, 0);
				}
				++P.SinceRun;
			}
			else
			{
				P.RunCharge = std::min(P.RunCharge + 1, 0x20);
				if (P.SinceRun > 2 && P.SinceRun < 0x0f && P.Dash == 0)
				{
					P.Dash = 1;
				}
				P.SinceRun = 0;
			}
			if (P.SpeedX != 0 || P.AccelerationX != 0 || P.SpeedY != 0 || P.Hanging != 0)
			{
				return;
			}
			if (P.Dash > 0 && P.SinceRun > 0 && P.SinceRun < 0x0f)
			{
				if ((P.Dash & 3) != 0)
				{
					C.PlaySoundAt(P.X, P.Y, 0x95, 0x14);
				}
				++P.Dash;
			}
			else if (P.SinceRun > 0x0f)
			{
				if (P.Dash < 0x15)
				{
					P.Dash = 0;
					return;
				}
				C.PlaySoundAt(P.X, P.Y, 0x0b);
				P.Dash = std::min(P.Dash, 0x50);
				P.SpeedX = P.Direction * P.Dash * 0x10000 / 4;
				P.AccelerationX = P.Direction * P.Dash * 0x800 / 16;
				P.Dash = (-0xfa - P.Dash) * 4;
			}
		}
	}

	void ControlPlayer(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.Frozen != 0)
		{
			ThawPlayer(C, Index);
			return;
		}
		HoldBack(C, P);
		ChangeInput(C, P);
		if (P.Character == Character::Bird || P.Character == Character::Frog)
		{
			ControlAnimal(C, Index);
			return;
		}
		if (P.FrogTime != 0)
		{
			--P.FrogTime;
		}
		if (P.Helpless > 0)
		{
			--P.Helpless;
		}
		Steer(C, P);
		if (P.Dying != 0 || C.S.LevelEnd != ELevelEnd::NotYet || P.Warping > 0)
		{
			LetGo(C, P);
			return;
		}
		Stomp(P);
		Run(C, P);
		Fire(C, P);
		Jump(C, Index);
		Rise(C, P);
		if (P.Input.Y > 0 && P.Hanging != 0)
		{
			P.SpeedY = 0x40000;
		}
		const FPlayerInput& Input = P.Input;
		if (Input.X == 0 && Input.Y == 0 && !Input.bFire && !Input.bNextWeapon && !Input.bJump && !Input.bRun)
		{
			++P.IdleTime;
		}
		else
		{
			P.AnimationHolds = 0;
			P.IdleTime = 0;
		}
		P.StickX = Input.X;
		P.StickY = Input.Y;
	}
}
