#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/RabbitLooks.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** After a pole or a tube the last shot is as long ago as this: the original has an address there for a number. */
		constexpr int32 LongAgoPole = 0x4c681c;
		constexpr int32 LongAgoTube = 0x4c6820;

		void Whirl(FPlayer& P, int32 SinceFire)
		{
			P.IdleTime = 0;
			P.bFireHeld = false;
			P.SinceFire = SinceFire;
		}

		void PlayPoleSound(FStepContext& C, const FPlayer& P, int32 Time)
		{
			if (IsAtStep(P, 0))
			{
				C.PlaySoundAt(P.X, P.Y, 0x46, 0, Time * -0x100 + 44000);
			}
		}

		void HoldStill(FPlayer& P)
		{
			P.SpeedX = 0;
			P.AccelerationX = 0;
			P.SpeedY = 0;
			P.AccelerationY = 0;
		}

		constexpr int32 TileMiddle = 0xf0000;

		void RoundHPole(FStepContext& C, FPlayer& P)
		{
			if (P.HPoleTime == 0)
			{
				P.SpeedX = P.PoleSpeed;
				P.X += P.Direction * 0x40000;
				P.Helpless = 0x46;
				P.SpeedY = -0x10000;
				P.Whirling = 0x23;
				PlayHurtSound(C, P);
			}
			else
			{
				P.Y = TileOf(P.Y + TileMiddle) * TileUnits + TileMiddle;
				P.X = TileOf(P.X + TileMiddle) * TileUnits + TileMiddle;
				HoldStill(P);
			}
			Show(C, P, Pose::RoundHPole, std::max(P.HPoleTime / 10, 1));
			PlayPoleSound(C, P, P.HPoleTime);
		}

		void RoundVPole(FStepContext& C, FPlayer& P)
		{
			if (P.VPoleTime == 0)
			{
				P.SpeedY = P.PoleSpeed;
				P.Y += P.PoleSpeed < 1 ? -0x80000 : 0x80000;
				P.Helpless = 0x23;
				P.SpeedX = 0;
				P.AccelerationX = 0;
				P.Whirling = 0x23;
				PlayHurtSound(C, P);
			}
			else
			{
				P.X = TileOf(P.X) * TileUnits + TileMiddle;
				P.Y = TileOf(P.Y) * TileUnits + TileMiddle;
				HoldStill(P);
			}
			Show(C, P, Pose::RoundVPole, std::max(P.VPoleTime / 10, 1));
			PlayPoleSound(C, P, P.VPoleTime);
		}

		void AnimateAlive(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			if (P.HPoleTime >= 0)
			{
				RoundHPole(C, P);
			}
			else if (P.VPoleTime >= 0)
			{
				RoundVPole(C, P);
			}
			else if (P.TubeTime != 0)
			{
				P.TubeTime += P.TubeTime < 0 ? 1 : -1;
				Show(C, P, Pose::Whirls, 4);
				Whirl(P, LongAgoTube);
			}
			else if (P.Whirling > 0)
			{
				--P.Whirling;
				// Whoever whirls already goes on as fast as before.
				if (!Shows(C, P, Pose::Whirls))
				{
					Show(C, P, Pose::Whirls, 4);
				}
				Whirl(P, LongAgoPole);
			}
			else if (P.bUnderWater)
			{
				AnimateSwimming(C, P);
			}
			else if (P.Swinging != 0)
			{
				AnimateSwinging(C, P);
			}
			else if (P.Riding != FPlayer::RidesNothing)
			{
				AnimateRiding(C, P);
			}
			else if (P.Special != 0)
			{
				AnimateSpecial(C, P);
			}
			else if (P.Carries != 0)
			{
				if (P.Carries < ObjectMaker::FirstPlayer)
				{
					ShowOnce(C, P, Pose::ThrowsUp, 4);
				}
				else
				{
					Show(C, P, Pose::Carries, 0x0c);
				}
			}
			else if (P.Slope != 0 && std::abs(P.SpeedX) > Pixel)
			{
				P.StepsPerFrame = 0x0b - PixelsPerStep(P.SpeedX);
				ShowWalk(C, P, P.StepsPerFrame, true);
			}
			else if (P.Hanging != 0)
			{
				AnimateHanging(C, P);
			}
			else if (P.Spring != 0)
			{
				AnimateSpring(C, P);
			}
			else if (!P.bRoomBelow)
			{
				AnimateOnGround(C, Index);
			}
			else
			{
				AnimateInAir(C, P);
			}
		}

		void AnimateHurt(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Begins = 0x46;
			P.IdleTime = 0;
			if (P.Dying == Begins)
			{
				P.AnimationHolds = 0;
				ShowOnce(C, P, Pose::IsHurt, 4);
				P.SpeedX = P.SpeedX > 0x20000 ? P.Direction * -0x20000 - P.SpeedX / 2 : P.Direction * -0x40000;
				if (P.SpeedY >= 0)
				{
					P.SpeedY = -0x40000;
				}
				--P.Dying;
				return;
			}
			P.Dying = Shows(C, P, Pose::IsHurt) && P.AnimationHolds == 0 ? 0 : P.Dying - 1;
			if (P.Dying < 1)
			{
				P.Invincible = -0xd2;
				P.Blinking = -0xd2;
			}
		}

		void LeaveFrogShape(FStepContext& C, FPlayer& P)
		{
			P.IdleTime = 0;
			if (!Shows(C, P, Pose::LeavesFrog))
			{
				ShowOnce(C, P, Pose::LeavesFrog, 7);
			}
			else if (P.AnimationHolds == 0)
			{
				P.FrogTime = 0;
				ShowStill(C, P, Pose::Stands, 0);
			}
		}

		/** Looks back to where the player is once it no longer looks up or down. */
		void LookBack(FStepContext& C, FPlayer& P)
		{
			// Without a sign, as in the original: in the first steps all of this is long ago.
			const uint32 Lately = static_cast<uint32>(C.S.Steps - 2);
			if (static_cast<uint32>(P.LastLook) < Lately)
			{
				P.LookTime = 0;
			}
			if (static_cast<uint32>(P.LastPush) < Lately)
			{
				P.PushTime = 0;
			}
			if (P.LookTime == 0)
			{
				P.LookOffset = Slowed(P.LookOffset, 4);
			}
			if (P.Character == Character::Spaz && P.SaucerTime > 0 && P.IdleTime < 0x8c)
			{
				if (P.SinceSaucer == 0)
				{
					P.IdleKind = Pose::FirstIdle;
				}
				if (++P.SinceSaucer > 0x46)
				{
					P.SaucerTime = 0;
					P.SinceSaucer = 1;
				}
			}
		}
	}

	void AnimateRabbit(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (std::abs(P.SpeedX) > 0x400 && (Shows(C, P, Pose::Lands) || Shows(C, P, Pose::LandsFromStomp)))
		{
			P.AnimationHolds = 0;
		}
		if (P.IdleTime == 0 && Shows(C, P, P.IdleKind))
		{
			P.AnimationHolds = 0;
		}
		const auto Animate = [&]
		{
			if (P.FrogTime != 0)
			{
				LeaveFrogShape(C, P);
			}
			else if (StepLevelEnd(C, Index))
			{
				return;
			}
			else if (P.WarpTarget != 0)
			{
				StepPlayerWarp(C, Index);
			}
			else if (P.Health == 0)
			{
				StepRabbitDeath(C, Index);
			}
			else if (P.Dying > 0)
			{
				AnimateHurt(C, P);
			}
			else
			{
				AnimateAlive(C, Index);
			}
		};
		Animate();
		LookBack(C, P);
	}
}
