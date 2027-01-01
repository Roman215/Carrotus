#include "Jazz1/Play/Pace.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** Every how many steps the speed changes by one; the ice of some worlds has its own. */
		bool GainsSpeed(const FPace& Pace, const FPlayer& Player, bool bAgainstTheWay)
		{
			if (Player.FastFeet != 0)
			{
				return Pace.bOddStep;
			}
			if (Pace.bInWater)
			{
				return (Pace.Step & 0x0f) == 0;
			}
			if (bAgainstTheWay)
			{
				return (Pace.Step & (Pace.bOnIce ? 3 : 1)) == 0;
			}
			return (Pace.Step & 7) == 0;
		}

		bool LosesSpeed(const FPace& Pace)
		{
			if (Pace.bInWater)
			{
				return (Pace.Step & 1) == 0;
			}
			return Pace.bOnIce ? (Pace.Step & 7) == 0 : Pace.bFourthStep;
		}
	}

	void SteerSide(const FPace& Pace, FPlayer& Player, int32 Side, bool bPressed)
	{
		const int32 Along = Player.SpeedX * Side;
		if (!bPressed)
		{
			if (Along > 0 && LosesSpeed(Pace))
			{
				Player.SpeedX = static_cast<int16>(Player.SpeedX - Side);
			}
			return;
		}
		Player.IdleTime = 0;
		const bool bStarts = Along == 0 && (Pace.bInWater || Player.FastFeet == 0);
		if (bStarts || GainsSpeed(Pace, Player, Along < 0))
		{
			Player.SpeedX = static_cast<int16>(Player.SpeedX + Side);
		}
		Player.bFacesRight = Side > 0;
	}

	int16 LimitSideways(const FPace& Pace, const FPlayer& Player, int16 Speed)
	{
		const bool bFast = Player.FastFeet != 0 || Player.bPushed;
		const int16 Most = Pace.bInWater ? (bFast ? 4 : 2) : bFast ? Pace.TopSpeed : 6;
		return std::clamp(Speed, static_cast<int16>(-Most), Most);
	}

	int16 RiseOfJump(const FPlayer& Player, bool bOffGround)
	{
		return static_cast<int16>(Player.JumpSpeed - (Player.FastFeet != 0 ? 2 : 0) - (bOffGround ? std::abs(Player.SpeedX) >> 1 : 0));
	}

	void CutJump(const FPace& Pace, FPlayer& Player)
	{
		if (Player.JumpLeft < 0)
		{
			Player.JumpLeft = static_cast<int16>(Player.JumpLeft + (Pace.bInWater ? (Pace.bFourthStep ? 1 : 0) : 1));
		}
	}

	void ChangeFall(const FPace& Pace, FPlayer& Player, bool bDives)
	{
		const auto IsStepOfJump = [&](int32 Every) { return (Pace.Step & (Every - 1)) == (Player.JumpStep & (Every - 1)); };
		if (Player.JumpLeft < 0)
		{
			constexpr int16 FastestInWater = -3;
			if (IsStepOfJump(Pace.bInWater ? 4 : 2))
			{
				++Player.JumpLeft;
			}
			Player.SpeedY = Pace.bInWater ? std::max(Player.JumpLeft, FastestInWater) : Player.JumpLeft;
		}
		else if (Pace.bInWater)
		{
			Player.SpeedY = static_cast<int16>((bDives ? 1 : 0) + (Pace.bOddStep ? (Player.FastFeet == 0 ? 1 : 2) : 0));
		}
		else if (Player.Flying == 0 && IsStepOfJump(2))
		{
			++Player.SpeedY;
		}
	}

	int16 LimitRise(const FPlayer& Player, int16 Speed)
	{
		return std::max(Speed, Player.bJumping ? int16{-5} : int16{-0x0c});
	}

	int16 LimitFall(const FPlayer& Player, int16 Speed)
	{
		return std::min(Speed, Player.FastFeet == 0 && !Player.bPushed ? int16{5} : int16{8});
	}
}
