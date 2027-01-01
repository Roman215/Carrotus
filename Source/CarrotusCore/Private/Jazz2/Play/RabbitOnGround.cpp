#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/RabbitLooks.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		bool PushesNothing(const FPlayer& P)
		{
			const bool bToRight = P.StickX < 1 || (P.bRoomRight && P.TouchedObject == 0);
			const bool bToLeft = P.StickX > -1 || (P.bRoomLeft && P.TouchedObject == 0);
			return bToRight && bToLeft;
		}

		void Land(FStepContext& C, FPlayer& P)
		{
			if (P.WantedSpeedY > 0x20000 && std::abs(P.SpeedX) < 0x8000)
			{
				P.IdleTime = 0;
				if (P.SinceStomp < 8)
				{
					ShowOnce(C, P, Pose::LandsFromStomp, 4);
				}
				else
				{
					ShowOnce(C, P, Pose::Lands, 2);
				}
			}
		}

		void Skid(FStepContext& C, FPlayer& P)
		{
			if (P.AccelerationX != 0 || P.ReversedTime != 0)
			{
				P.SkidTime = 0;
				if (Shows(C, P, Pose::BeginsSkid) || Shows(C, P, Pose::EndsSkid))
				{
					P.AnimationHolds = 0;
				}
				return;
			}
			if (std::abs(P.SpeedX) < Pixel)
			{
				if (P.SkidTime < 0x15 || !Shows(C, P, Pose::Skids))
				{
					P.SkidTime = 0;
					return;
				}
				P.AnimationHolds = 0;
				ShowOnce(C, P, Pose::EndsSkid, 3);
				return;
			}
			if (P.SkidTime == 0)
			{
				ShowOnce(C, P, Pose::BeginsSkid, 3);
			}
			else
			{
				Show(C, P, Pose::Skids, 6);
			}
			++P.SkidTime;
		}

		/** The weapon is down: what the feet and hands do shows. */
		void ShowGait(FStepContext& C, FPlayer& P)
		{
			Land(C, P);
			if (PushesNothing(P))
			{
				P.PushTime = 0;
			}
			else if (++P.PushTime > 0x10)
			{
				Show(C, P, Pose::Pushes, 8);
			}
			Skid(C, P);
		}

		void ShowShooting(FStepContext& C, FPlayer& P)
		{
			P.SkidTime = 0;
			if (Shows(C, P, Pose::LandsFromStomp) || Shows(C, P, Pose::Lands) || Shows(C, P, Pose::BeginsSkid) || Shows(C, P, Pose::EndsSkid))
			{
				P.AnimationHolds = 0;
			}
			if (P.SpeedX == 0)
			{
				Show(C, P, P.ReversedTime == 0 ? Pose::Stands : Pose::StandsDizzy, 6);
			}
			else
			{
				ShowWalk(C, P, 0x0b - PixelsPerStep(P.SpeedX), false);
			}
		}

		void WindDash(FStepContext& C, FPlayer& P)
		{
			Show(C, P, Pose::Stands, 5);
			if (P.Dash == 1)
			{
				ShowOnce(C, P, Pose::BeginsDash, 4);
			}
			if (P.Dash > 0x23)
			{
				AddSpark(C, P.X - P.Direction * 0x60000, P.Y + 0x160000, -P.Direction);
			}
			if (P.Dash > 0x0f)
			{
				P.AnimationHolds = 0;
				Show(C, P, Pose::WindsDash, std::max(10 - P.Dash / 8, 1));
			}
		}

		void Balance(FStepContext& C, FPlayer& P)
		{
			P.IdleTime = 0;
			const int32 Before = P.Animation;
			++P.AtEdge;
			int32 Pose = Pose::Balances;
			if (C.FrameCount(Before) * 5 < P.AtEdge)
			{
				if (P.Character == Character::Spaz || IsFirstJazz(P))
				{
					P.AtEdge = 0;
				}
				else
				{
					Pose = Pose::Stands;
				}
			}
			if (P.AnimationHolds == 0)
			{
				if (!Shows(C, P, Pose))
				{
					P.AnimationStep = 0;
					P.SinceFrame = 0;
				}
				Show(C, P, Pose, 5);
			}
			if (IsAtStep(P, 1) && Shows(C, P, Pose::Balances) && P.Character != Character::Lori && !IsFirstJazz(P))
			{
				C.PlaySoundAt(P.X, P.Y, P.Character == Character::Jazz ? 0x10b : 0x1b8);
			}
		}

		void Crouch(FStepContext& C, FPlayer& P)
		{
			++P.LookTime;
			P.LastLook = C.S.Steps;
			if (P.LookTime > 0x1e)
			{
				P.LookOffset += P.LookOffset < 0 ? 3 : P.LookOffset < 0x3c ? 1 : 0;
			}
			if (P.SinceFire < P.FireDelay + 0x0f)
			{
				ShowShot(C, P, Pose::CrouchedShoots, Pose::CrouchedAfterShot);
			}
			else
			{
				ShowStill(C, P, Pose::Crouches, 1);
			}
		}

		void Stand(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			if (P.SpeedX != 0)
			{
				P.Dash = std::min(P.Dash, 0);
			}
			else if (P.SinceFire < P.FireDelay + 0x1e)
			{
				if (P.Aim == 0)
				{
					ShowShot(C, P, Pose::Shoots, Pose::AfterShot);
				}
				else if (P.Aim == AimsUp)
				{
					ShowShot(C, P, Pose::ShootsUp, Pose::AfterShotUp);
					++P.LookTime;
					P.LastLook = C.S.Steps;
				}
			}
			else if (P.ReversedTime != 0)
			{
				Show(C, P, Pose::StandsDizzy, 7);
			}
			else if (P.Dash > 0)
			{
				WindDash(C, P);
			}
			else if (P.AtEdge > 0)
			{
				Balance(C, P);
			}
			else
			{
				AnimateIdle(C, Index);
			}
		}

		void Go(FStepContext& C, FPlayer& P)
		{
			if (P.Dash < -1000)
			{
				ShowOnce(C, P, Pose::Dashes, 2);
				P.Dash += 1000;
				return;
			}
			if (std::abs(P.SpeedX) <= 0x4000 || P.AccelerationX == 0)
			{
				return;
			}
			if (P.TouchedObject != 0)
			{
				++P.PushTime;
				P.LastPush = C.S.Steps;
			}
			if (P.PushTime < 0x11)
			{
				ShowWalk(C, P, 0x0b - PixelsPerStep(P.SpeedX), true);
			}
			else
			{
				Show(C, P, Pose::Pushes, 8);
			}
		}
	}

	void AnimateOnGround(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.SpeedY != 0)
		{
			return;
		}
		P.CopterTime = 0;
		if (P.SinceFire > P.FireDelay + LowersAfter)
		{
			ShowGait(C, P);
		}
		else
		{
			ShowShooting(C, P);
		}
		if (P.StickY < 1 || P.AccelerationX != 0)
		{
			P.CrouchTime = 0;
		}
		else
		{
			++P.CrouchTime;
			P.LastCrouch = C.S.Steps;
		}
		if (P.CrouchTime < 5 || P.Stomp < 0x56)
		{
			Stand(C, Index);
		}
		else
		{
			Crouch(C, P);
		}
		Go(C, P);
	}
}
