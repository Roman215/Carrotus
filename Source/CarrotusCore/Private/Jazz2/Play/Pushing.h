#pragma once

#include "Jazz2/Play/Objects.h"

namespace Carrotus::Jazz2
{
	/** What players push about and stand on. While it stands in the ice Own[7] remembers where it was pushed to. */
	inline int32& PushedTo(FObject& O)
	{
		return O.Own[7];
	}

	/** Nobody pushes it or stands on it any longer. */
	void LetGo(FStepContext& C, int32 Index);
	/** Players beside it are stopped and those above are carried. The sum of who pushes to the right less who pushes to the left. */
	int32 FindPushers(FStepContext& C, int32 Index);
	/** Moves it a little where the way is free, and says how far. */
	int32 Push(FStepContext& C, int32 Index, int32 Direction);
	/** The common behaviour on the ground and in the air. */
	void StandToPush(FStepContext& C, int32 Index);
	void FallToPush(FStepContext& C, int32 Index);
	/** What lands on a spring sets it off; its number, or 0. */
	int32 TouchSpring(FStepContext& C, int32 Index, int32 X, int32 Y);

	constexpr uint8 FallsDown = ObjectState::Falls;
	constexpr uint8 BreaksOpen = 0x10;
}
