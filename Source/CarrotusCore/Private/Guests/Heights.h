#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Guests
{
	/** Pixels someone of the first game rises whose speed is Steps, is one less from the first step on and falls by one every other step, when they are no faster than Fastest. */
	int32 HeightOfRise(int32 Steps, int32 Fastest);
	/** With what speed someone of the second game rises so many pixels who is off the ground already, in its own units. */
	int32 SpeedToRise(int32 Height);
	/** The same for a jump, whose first step nothing slows. */
	int32 SpeedToJump(int32 Height);
	/** The speed of the second game's jumps, below 0, once they go higher by so many of the first one's steps; and how many it was raised by. */
	int32 RaisedJump(int32 Speed, int32 Times);
	int32 TimesRaised(int32 Speed);
}
