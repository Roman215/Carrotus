#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** The end sign is reached: the view goes to it and the sums are made. */
	void StartLevelEnd(FPlayContext& C, int32 CameraX, int32 CameraY);
	/** The level is left at once for another. */
	void LeaveFor(FPlayContext& C, uint8 Level, uint8 World);
	/** The points for time and percents run up. */
	void CountLevelEnd(FPlayContext& C);
	/** The player will not wait: everything still to be counted is given at once. */
	void FinishLevelEnd(FPlayContext& C);
}
