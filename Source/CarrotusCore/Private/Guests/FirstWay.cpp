#include "Jazz2/Play/FirstWay.h"

#include "Heights.h"
#include "Jazz1/Play/Pace.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The first game's levels each have their own. With these players come as high as this game's own do, whom its levels are built for. */
		constexpr int16 JumpSpeed = -14;
		constexpr int16 LeapSpeed = -21;
		/** The fastest that is gone here in a step, and counts for a jump. */
		constexpr int16 FastestGone = 8;
		/** A fall begins with less than a pixel, by which this game tells that somebody does not stand. */
		constexpr int32 HardlyFalls = 0x2000;

		int16 InPixels(int32 Speed)
		{
			return static_cast<int16>((Speed + Pixel / 2) >> 16);
		}

		Jazz1::FPace PaceOf(const FStepContext& C, const FPlayer& P)
		{
			Jazz1::FPace Pace;
			Pace.Step = static_cast<uint16>(C.S.Steps);
			Pace.bOddStep = (Pace.Step & 1) != 0;
			Pace.bFourthStep = (Pace.Step & 3) == 0;
			Pace.bInWater = P.bUnderWater;
			Pace.TopSpeed = 16;
			return Pace;
		}

		/** A player of this game as the first one knows its own. */
		Jazz1::FPlayer AtHome(const FPlayer& P)
		{
			Jazz1::FPlayer Home;
			Home.SpeedX = InPixels(P.SpeedX);
			Home.SpeedY = InPixels(P.SpeedY);
			Home.JumpSpeed = static_cast<int16>(JumpSpeed - Guests::TimesRaised(P.JumpSpeed));
			Home.JumpLeft = P.JumpLeft;
			Home.JumpStep = P.JumpStep;
			Home.FastFeet = P.RunCharge > 0 ? 1 : 0;
			Home.bJumping = true;
			Home.bFacesRight = P.Direction > 0;
			return Home;
		}

		bool IsInOwnJump(const FPlayer& P)
		{
			return P.JumpLeft < 0 && P.SpeedY == P.JumpGave;
		}

		void Begin(const FStepContext& C, FPlayer& P, const Jazz1::FPlayer& Home, int16 Speed)
		{
			P.JumpLeft = Speed;
			P.JumpStep = static_cast<uint16>(C.S.Steps);
			P.JumpGave = P.SpeedY = Jazz1::LimitRise(Home, Speed) * Pixel;
		}
	}

	void SteerFirstWay(const FStepContext& C, FPlayer& P)
	{
		constexpr int16 FastestUphill = 5;
		const Jazz1::FPace Pace = PaceOf(C, P);
		Jazz1::FPlayer Home = AtHome(P);
		const int32 Stick = P.Input.X;
		if (P.Slope == -1 && Home.FastFeet == 0)
		{
			Home.SpeedX = std::clamp(Home.SpeedX, static_cast<int16>(-FastestUphill), FastestUphill);
		}
		if (Stick == 0)
		{
			Home.SpeedX = std::clamp(Home.SpeedX, static_cast<int16>(-FastestGone), FastestGone);
		}
		Jazz1::SteerSide(Pace, Home, -1, Stick < 0);
		Jazz1::SteerSide(Pace, Home, 1, Stick > 0);
		P.SpeedX = Jazz1::LimitSideways(Pace, Home, Home.SpeedX) * Pixel;
		// Too little to go anywhere, but this game asks by it whether someone wants to.
		P.AccelerationX = Stick;
	}

	void BeginFirstJump(const FStepContext& C, FPlayer& P, bool bFromGround)
	{
		Jazz1::FPlayer Home = AtHome(P);
		Home.SpeedX = std::clamp(Home.SpeedX, static_cast<int16>(-FastestGone), FastestGone);
		Begin(C, P, Home, Jazz1::RiseOfJump(Home, bFromGround));
	}

	bool CutFirstJump(const FStepContext& C, FPlayer& P)
	{
		if (!IsInOwnJump(P))
		{
			return false;
		}
		Jazz1::FPlayer Home = AtHome(P);
		Jazz1::CutJump(PaceOf(C, P), Home);
		P.JumpLeft = Home.JumpLeft;
		return true;
	}

	bool SwimFirstWay(const FStepContext& C, FPlayer& P)
	{
		constexpr int32 SwimsWith = 3;
		/** From here on this game lets nobody dive again who has come up. */
		constexpr int32 Surface = 0xc0000;
		if (!P.Input.bJump && P.Input.Y >= 0)
		{
			CutFirstJump(C, P);
			return false;
		}
		Jazz1::FPlayer Home = AtHome(P);
		if (P.Input.bJump && P.Y <= C.S.WaterLevel + Surface)
		{
			Home.JumpSpeed = LeapSpeed;
			Begin(C, P, Home, Jazz1::RiseOfJump(Home, false));
			return true;
		}
		P.JumpLeft = static_cast<int16>(Jazz1::RiseOfJump(Home, false) / SwimsWith);
		P.JumpStep = static_cast<uint16>(C.S.Steps);
		P.JumpGave = P.SpeedY;
		return false;
	}

	std::optional<int32> FallFirstWay(const FStepContext& C, FPlayer& P)
	{
		if (!IsInOwnJump(P))
		{
			P.JumpLeft = 0;
			const bool bThrown = P.Spring != 0 || P.Weightless != 0 || (P.SpeedY < 0 && P.SpeedY != P.JumpGave);
			if (!P.bRoomBelow || bThrown)
			{
				P.JumpGave = 0;
				return std::nullopt;
			}
		}
		Jazz1::FPlayer Home = AtHome(P);
		Jazz1::ChangeFall(PaceOf(C, P), Home, P.Input.Y > 0);
		const int32 Speed = Home.SpeedY < 0 ? Jazz1::LimitRise(Home, Home.SpeedY) : Jazz1::LimitFall(Home, Home.SpeedY);
		P.JumpLeft = Home.JumpLeft;
		P.JumpGave = P.SpeedY = Speed == 0 && Home.JumpLeft == 0 ? HardlyFalls : Speed * Pixel;
		// The first game's players go a pixel more than the speed says, both up and down.
		return (Speed + (Speed > 0 ? 1 : Speed < 0 ? -1 : 0)) * Pixel;
	}
}
