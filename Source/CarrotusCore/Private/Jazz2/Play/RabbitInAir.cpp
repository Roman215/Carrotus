#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/RabbitLooks.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		void Rise(FStepContext& C, FPlayer& P)
		{
			if (P.SinceFire < P.FireDelay + 0x14)
			{
				ShowShot(C, P, Pose::AirShoots, Pose::AirAfterShot);
				return;
			}
			const int32 Speed = std::abs(P.SpeedX);
			if (Speed < 0x8000)
			{
				Show(C, P, P.bDoubleJumped ? Pose::Tumbles : Pose::Rises, P.bDoubleJumped ? 3 : 8);
			}
			else if (Speed > 0x80000 && P.RunCharge != 0)
			{
				if (P.Character == Character::Spaz && !Shows(C, P, Pose::Whirls))
				{
					if (const uint32 Cry = C.Random() & 3; Cry < 2)
					{
						C.PlaySoundAt(P.X, P.Y, Cry == 0 ? 0x1b8 : 0x1b6);
					}
				}
				Show(C, P, Pose::Whirls, 8);
			}
			else if (P.bDoubleJumped)
			{
				Show(C, P, Pose::Tumbles, 8);
			}
			else if (!Shows(C, P, Pose::JumpsAhead))
			{
				ShowStill(C, P, Pose::JumpsAhead, 0);
			}
			else if (P.AnimationStep < 7)
			{
				Show(C, P, Pose::JumpsAhead, 1);
			}
			else
			{
				ShowStill(C, P, Pose::JumpsAhead, 7);
			}
		}

		void FallInStomp(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Falls = 0x28;
			if (P.Stomp > 4)
			{
				P.LookOffset += P.LookOffset < 0 ? 6 : P.LookOffset < 0x14 ? 4 : P.LookOffset < 0x3c ? 2 : 0;
				++P.LookTime;
				P.LastLook = C.S.Steps;
			}
			if (P.Stomp < Falls)
			{
				Show(C, P, Pose::Tumbles, std::max(5 - P.Stomp / 16, 1));
				return;
			}
			if (P.Stomp == Falls)
			{
				C.PlaySoundAt(P.X, P.Y, 0x53, 0x20, 0x8133);
			}
			Show(C, P, Pose::Stomps, std::min((P.Stomp - Falls) / 8 + 1, 4));
		}

		void HangShooting(FStepContext& C, FPlayer& P)
		{
			const bool bUp = P.Aim == AimsUp;
			if (P.SinceFire > P.FireDelay + LowersAfter)
			{
				P.AnimationHolds = 0;
				Show(C, P, bUp ? Pose::HangsAfterShotUp : Pose::HangsAfterShot, 5);
			}
			else
			{
				ShowOnce(C, P, bUp ? Pose::HangsShootsUp : Pose::HangsShoots, P.FireDelay / 2);
			}
		}

		void HangStill(FStepContext& C, FPlayer& P, bool bLoriSwings)
		{
			const bool bOne = P.Character != Character::Spaz && (P.Character != Character::Lori || bLoriSwings) && P.IdleTime % 0x8c < 0x47;
			Show(C, P, bOne ? Pose::HangsOne : Pose::HangsTwo, 7);
		}
	}

	void AnimateInAir(FStepContext& C, FPlayer& P)
	{
		P.CrouchTime = 0;
		if (P.SpeedY < 1)
		{
			Rise(C, P);
		}
		else if (P.Stomp >= 0 && P.Stomp < FPlayer::NoStomp)
		{
			FallInStomp(C, P);
		}
		else if (P.CopterTime == 0)
		{
			if (P.SinceFire < P.FireDelay + 0x14)
			{
				ShowShot(C, P, Pose::AirShoots, Pose::AirAfterShot);
			}
			else
			{
				Show(C, P, std::abs(P.SpeedX) < Pixel ? Pose::Falls : Pose::FallsAhead, 8);
			}
		}
		else if (P.SinceFire >= P.FireDelay + 0x14)
		{
			Show(C, P, Pose::Copters, 4);
		}
		else if (P.SinceFire > P.FireDelay)
		{
			Show(C, P, Pose::CoptersAfterShot, 5);
		}
		else
		{
			Show(C, P, Pose::CoptersShoots, P.FireDelay / 2);
		}
	}

	void AnimateSpring(FStepContext& C, FPlayer& P)
	{
		P.IdleTime = 0;
		if (!P.bRoomAbove || P.SpeedY > -Pixel)
		{
			P.Spring = 0;
		}
		if (P.SinceFire < P.FireDelay + 0x14)
		{
			ShowShot(C, P, Pose::AirShoots, Pose::AirAfterShot);
		}
		else
		{
			Show(C, P, Pose::Tumbles, std::max(P.SpeedY / Pixel + 10, 1));
		}
	}

	void AnimateHanging(FStepContext& C, FPlayer& P)
	{
		if (P.SinceFire < P.FireDelay + 0x19)
		{
			const bool bShoots = P.SinceFire <= P.FireDelay + LowersAfter;
			HangShooting(C, P);
			if (bShoots)
			{
				P.SpeedX = 0;
				P.AccelerationX = 0;
			}
			return;
		}
		if (P.SpeedX == 0)
		{
			HangStill(C, P, false);
			return;
		}
		const int32 Pull = Sine((P.AnimationStep & 0x0f) * 0x40);
		if (P.SpeedX >= Pixel)
		{
			P.SpeedX = Pixel + Pull;
		}
		else if (P.SpeedX <= -Pixel)
		{
			P.SpeedX = -Pixel - Pull;
		}
		if (P.RunCharge != 0)
		{
			P.SpeedX *= 2;
		}
		Show(C, P, Pose::ClimbsAlong, 4);
		if (IsAtStep(P, 2) || IsAtStep(P, 7))
		{
			C.PlaySoundAt(P.X, P.Y, 0xa5, 0x14, 8000);
		}
	}

	void AnimateSpecial(FStepContext& C, FPlayer& P)
	{
		if (P.Character == Character::Lori)
		{
			const int32 Ends = LastStepOf(C, Character::Lori, Pose::SpecialBegins) * 4;
			if (P.Special >= Ends)
			{
				P.Helpless = 0;
				P.Special = 0;
				return;
			}
			P.SpeedX = P.Special < 0x0e ? P.Direction * P.Special * P.Special * 0x4000 : P.SpeedX - P.SpeedX / 16;
			P.Helpless = Ends - P.Special;
			ShowStill(C, P, Pose::SpecialBegins, P.Special / 4);
		}
		else if (P.Special < 0x1c)
		{
			ShowStill(C, P, Pose::SpecialBegins, P.Special / 4);
		}
		else if (P.Special < 0x46)
		{
			Show(C, P, Pose::SpecialFlies, 4);
		}
	}

	void AnimateRiding(FStepContext& C, FPlayer& P)
	{
		if (!P.bRoomAbove || P.SpeedY > 0)
		{
			P.Spring = 0;
		}
		if (P.Riding == FPlayer::RidesAirboard)
		{
			Show(C, P, Pose::FliesBoard, 6);
		}
		else if (P.Riding < 2)
		{
			if (P.SinceFire < P.FireDelay + 0x14)
			{
				ShowShot(C, P, Pose::CoptersShoots, Pose::CoptersAfterShot);
			}
			else
			{
				Show(C, P, Pose::Copters, 4);
			}
		}
		else if (P.SinceFire < P.FireDelay + 0x19)
		{
			HangShooting(C, P);
		}
		else
		{
			HangStill(C, P, true);
		}
	}

	void AnimateSwinging(FStepContext& C, FPlayer& P)
	{
		constexpr int32 Pictures = 10;
		const FObject& Vine = C.Object(P.Swinging);
		P.IdleTime = 0;
		P.X = Vine.X;
		P.Y = Vine.Y;
		P.SpeedX = Vine.SpeedX;
		P.SpeedY = Vine.SpeedY;
		const bool bToLeft = Vine.Own[5] < 0;
		P.Direction = bToLeft ? int8{-1} : int8{1};
		ShowStill(C, P, Pose::Swings, std::clamp((bToLeft ? 0x100 - Vine.Own[2] : Vine.Own[2]) / 0x19, 0, Pictures));
	}

	void AnimateSwimming(FStepContext& C, FPlayer& P)
	{
		const int32 StepsPerFrame = std::max(10 - std::abs(P.SpeedX / 0x8000), 4);
		const auto Turned = [&](int32 Turns, int32 Goes)
		{
			if (Shows(C, P, Goes) || Shows(C, P, Turns))
			{
				Show(C, P, Goes, StepsPerFrame);
			}
			else
			{
				ShowOnce(C, P, Turns, 7);
			}
		};
		if (P.SpeedY < -0x20000)
		{
			Turned(Pose::TurnsUp, Pose::SwimsUp);
		}
		else if (P.SpeedY > 0x20000)
		{
			Turned(Pose::TurnsDown, Pose::SwimsDown);
		}
		else
		{
			Show(C, P, Pose::Swims, StepsPerFrame);
		}
	}
}
