#include "Jazz2/Play/FirstArms.h"
#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The moves that crouching and jumping begin: Jazz flies up, Spaz kicks ahead, Lori kicks upwards. */
		void StepSpecial(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Winds = 0x10;
			constexpr int32 JazzEnds = 0x2d;
			constexpr int32 LoriEnds = 0x2d;
			constexpr int32 SpazEnds = 0x46;
			if (P.Special == 0)
			{
				return;
			}
			P.Stomp = FPlayer::NoStomp;
			++P.Special;
			if (P.HPoleTime > 0 || P.VPoleTime > 0 || P.TubeTime != 0)
			{
				P.Special = 0;
				return;
			}
			const auto Stand = [&P]
			{
				P.SpeedX = 0;
				P.SpeedY = 0;
			};
			switch (P.Character)
			{
			case Character::Jazz:
			case Character::FirstJazz:
				if (!P.bRoomAbove || P.Special > JazzEnds)
				{
					P.Special = 0;
				}
				else if (P.Special < Winds)
				{
					Stand();
				}
				else
				{
					P.SpeedY = (P.Special - 0x100) * 0x800;
				}
				break;
			case Character::Spaz:
				if (IsBlockedAhead(P))
				{
					P.Special = 0;
				}
				if (P.Special < Winds)
				{
					if (P.Special == 2)
					{
						C.PlaySoundAt(P.X, P.Y, 0x1b4 + static_cast<int32>(C.Random() & 1));
					}
					Stand();
				}
				else if (P.Special > SpazEnds)
				{
					P.Special = 0;
				}
				else
				{
					P.SpeedY = std::min(P.Special - 0x20, 0) * 0x2000;
					P.SpeedX = P.Direction * 0x100000;
				}
				break;
			case Character::Lori:
				if (P.Special < Winds)
				{
					Stand();
				}
				else if (P.Special > LoriEnds)
				{
					P.Special = 0;
				}
				break;
			default:
				break;
			}
		}

		void ShowAirboard(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Turned = 0x0e;
			constexpr int32 PuffAnimation = 4;
			if (P.Riding == FPlayer::RidesNothing)
			{
				P.BoardTurn = 0;
			}
			if (P.Riding != FPlayer::RidesAirboard)
			{
				return;
			}
			if (P.BoardTurn > 0 && P.BoardTurn < Turned)
			{
				P.StepsPerFrame = 0x100;
				P.SinceFrame = 0;
				P.Animation = C.AnimationOf(P.Character, 1);
				P.AnimationHolds = 0;
				P.bFireHeld = false;
				P.AnimationStep = static_cast<int8>(P.BoardTurn / 2);
				P.SinceFire = 0x46;
			}
			else if (P.AnimationHolds == 0)
			{
				P.StepsPerFrame = 6;
				P.Animation = C.AnimationOf(P.Character, 0);
			}
			if ((C.S.Steps & 7) == 0)
			{
				AddEffect(C, P.X - P.Direction * 0x100000, P.Y + 0xc0000 + Sine(C.S.Steps * 0x0c) * 8, C.AnimationOf(AnimationSet::Pickups, PuffAnimation));
			}
		}
	}

	namespace
	{
		/** The first game's Jazz shows some poses at the pace he has them at home. */
		int32 StepsPerFrame(const FStepContext& C, const FPlayer& P)
		{
			constexpr int32 StandsStill = 0x100;
			if (!IsFirstJazz(P) || P.AnimationHolds != 0 || P.StepsPerFrame == StandsStill)
			{
				return P.StepsPerFrame;
			}
			const FFirstJazz& Jazz = *C.World.FirstJazz;
			const auto Pose = static_cast<std::size_t>(P.Animation - C.AnimationOf(P.Character, 0));
			if (Pose >= Jazz.bOwnPace.size() || !Jazz.bOwnPace[Pose])
			{
				return P.StepsPerFrame;
			}
			return Jazz.StepsOfPicture[std::min(static_cast<std::size_t>(std::abs(P.SpeedX) / Pixel), Jazz.StepsOfPicture.size() - 1)] - 1;
		}
	}

	void StepAnimation(FStepContext& C, FPlayer& P)
	{
		const int32 Count = C.FrameCount(P.Animation);
		++P.SinceFrame;
		if (P.SinceFrame > StepsPerFrame(C, P))
		{
			++P.AnimationStep;
			P.SinceFrame = 0;
			if (P.AnimationStep >= Count)
			{
				P.AnimationStep = static_cast<int8>(P.AnimationHolds == 0 ? 0 : Count - 1);
				P.AnimationHolds = 0;
			}
		}
		else if (P.AnimationStep >= Count)
		{
			P.AnimationStep = 0;
		}
		P.Frame = C.FrameAt(P.Animation, P.AnimationStep);
	}

	namespace
	{
		int32& AmmoNow(FPlayer& P)
		{
			return P.Ammo[static_cast<std::size_t>(P.Weapon)];
		}

		/** An empty weapon gives way to the next lower one that is not, then to the highest. */
		void DropEmptyWeapon(const FStepContext& C, FPlayer& P)
		{
			if (HasShots(C, P, P.Weapon))
			{
				return;
			}
			P.PowerUp[static_cast<std::size_t>(P.Weapon)] = 0;
			const auto GoDown = [&]
			{
				while (!HasShots(C, P, P.Weapon) && P.Weapon != 0)
				{
					--P.Weapon;
				}
			};
			GoDown();
			if (P.Weapon == 0)
			{
				P.Weapon = WeaponCount - 1;
				GoDown();
			}
		}
	}

	void StepWeapon(FStepContext& C, int32 Index)
	{
		constexpr int32 Blaster = 0;
		constexpr int32 Toaster = 5;
		constexpr int32 FlameSound = 0x62;
		FPlayer& P = C.Player(Index);
		const bool bFirstGames = FiresFirstWeapon(C.World, P);
		const bool bEndless = C.World.IsEndless(P.Weapon);
		if (P.Weapon == Toaster && !bFirstGames && P.SinceFire <= P.FireDelay)
		{
			if (P.Y < C.S.WaterLevel)
			{
				P.SoundPlace = C.PlayLastingSoundAt(P.X, P.Y, FlameSound, 0, 0, P.SoundPlace);
			}
			if (HasShots(C, P, P.Weapon))
			{
				const int32 Wait = 6 - std::abs(P.SpeedY / 0x40000);
				if (Wait < 2 || P.SinceFire % Wait == 0)
				{
					FirePlayer(C, Index);
				}
				AmmoNow(P) -= bEndless ? 0 : 1;
			}
			DropEmptyWeapon(C, P);
		}
		else if (P.SinceFire == 0)
		{
			if (P.Weapon == Blaster && P.ShieldTime > 0)
			{
				FirePlayer(C, Index);
				return;
			}
			if (HasShots(C, P, P.Weapon))
			{
				FirePlayer(C, Index);
				AmmoNow(P) = std::max(AmmoNow(P) - (bEndless ? 0 : bFirstGames ? AmmoOfFirstShot(P) : 1), 0);
			}
			if (P.Weapon == Blaster && AmmoNow(P) < 1)
			{
				AmmoNow(P) = 100;
			}
			DropEmptyWeapon(C, P);
		}
	}

	namespace
	{
		void HoldShieldSound(FStepContext& C, FPlayer& P, int32 Sample)
		{
			const int32 Volume = Sine(C.S.Steps * 8) / 0x1000 + 0x40;
			P.ShieldSoundPlace = C.PlayLastingSoundAt(P.X, P.Y, Sample, Volume, 0, P.ShieldSoundPlace);
		}

		void StepShield(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Over = -0x80;
			if (P.ShieldTime <= Over)
			{
				P.Shield = 0;
				return;
			}
			if (--P.ShieldTime <= Over)
			{
				return;
			}
			switch (P.Shield)
			{
			case 1:
				HoldShieldSound(C, P, 0x4c);
				break;
			case 2:
				if ((C.Random() & 0x3f) == 0x0d)
				{
					C.PlaySoundAt(P.X, P.Y, 0x8d, 0, static_cast<int32>(C.Random() & 0xfff) + 0x2134);
				}
				break;
			case 3:
				HoldShieldSound(C, P, 0x9a);
				break;
			case 4:
				HoldShieldSound(C, P, 0x99);
				break;
			default:
				break;
			}
		}

		void StepTimes(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			P.Invincible = Nearer(P.Invincible);
			if (P.SugarRush > 0 && --P.SugarRush < 1)
			{
				C.Out.Music = EMusicOrder::Resumes;
			}
			if (RidesObject(P))
			{
				const EBehaviour Ridden = RiddenBy(C, P).Behaviour;
				if (Ridden != EBehaviour::Copter && Ridden != EBehaviour::Cheshire2)
				{
					P.Riding = FPlayer::RidesNothing;
				}
			}
			P.Weightless -= P.Weightless > 0 ? 1 : 0;
			P.Path[static_cast<std::size_t>(C.S.Steps % FPlayer::PathLength)] = Wrapped((P.X >> 16) + int64{P.Y & ~0xffff});
			P.Blinking = Nearer(P.Blinking);
			StepShield(C, P);
			if (P.Character != Character::Frog)
			{
				P.Changing = Nearer(P.Changing);
			}
		}
	}

	void AnimatePlayer(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.Character == Character::Bird)
		{
			AnimateBird(C, Index);
		}
		else if (P.Character == Character::Frog)
		{
			AnimateFrog(C, Index);
		}
		else
		{
			AnimateRabbit(C, Index);
		}
		ShowAirboard(C, P);
		StepAnimation(C, P);
	}

	void StepPlayer(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		MovePlayer(C, Index);
		if (P.Frozen != 0)
		{
			--P.Frozen;
			return;
		}
		if (P.Dash < 0)
		{
			++P.Dash;
			if (IsBlockedAhead(P))
			{
				P.Dash = 0;
			}
		}
		StepSpecial(C, P);
		AnimatePlayer(C, Index);
		if (P.Character == Character::Bird)
		{
			constexpr int32 WingsDown = 6;
			if (P.SinceFrame == 0 && P.AnimationStep == WingsDown)
			{
				C.PlaySoundAt(P.X, P.Y, (C.Random() & 1) == 0 ? 0x47 : 0x46, 0x28);
			}
		}
		else if (P.Character != Character::Frog)
		{
			StepWeapon(C, Index);
		}
		StepTimes(C, Index);
	}
}
