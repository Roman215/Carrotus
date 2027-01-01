#pragma once

#include "Jazz1/Play/PlayerState.h"

namespace Carrotus::Jazz1
{
	/** What the first game's hero gathers his speeds by, beside the keys. The second game asks for it too, where he plays there. */
	struct FPace
	{
		uint16 Step = 0;
		bool bOddStep = false;
		bool bFourthStep = false;
		bool bInWater = false;
		/** The ice of some worlds. */
		bool bOnIce = false;
		/** With fast feet. */
		int16 TopSpeed = 0;
	};

	/** Speeds up to one side, or slows down where the key for it is up. */
	void SteerSide(const FPace& Pace, FPlayer& Player, int32 Side, bool bPressed);
	int16 LimitSideways(const FPace& Pace, const FPlayer& Player, int16 Speed);
	/** The faster off the ground, the higher. */
	int16 RiseOfJump(const FPlayer& Player, bool bOffGround);
	/** Letting go ends a jump early. */
	void CutJump(const FPace& Pace, FPlayer& Player);
	/** What jumping, water and weight make of the way up or down. */
	void ChangeFall(const FPace& Pace, FPlayer& Player, bool bDives);
	int16 LimitRise(const FPlayer& Player, int16 Speed);
	int16 LimitFall(const FPlayer& Player, int16 Speed);
}
