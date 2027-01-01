#pragma once

#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	/** States that the robot and Devan in it tell each other. */
	namespace RobotState
	{
		inline constexpr uint8 Enters = 0x18;
		inline constexpr uint8 DevanIsLeft = 0x19;
	}
}
