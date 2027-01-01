#pragma once

#include "Input/Rumble.h"

#include <optional>

namespace Carrotus
{
	/** What somebody has felt of a step of play. */
	struct FFelt
	{
		bool bHurt = false;
		/** Their life ends. */
		bool bDies = false;
		/** How near to them something went off: 1 where they are, 0 where nobody feels it any more. */
		float Blast = 0.0f;
	};

	/** The controllers shake in the hands of whom something happens to, and are still again a moment later. */
	class FShakes
	{
	public:
		/** The controller is that of whoever felt it; nothing where they have none. The harder shake counts. */
		CARROTUSCORE_API void Feel(std::optional<int32> Controller, const FFelt& Felt);
		CARROTUSCORE_API void Step();
		CARROTUSCORE_API FRumbles Now() const;

	private:
		struct FShake
		{
			/** As it began. */
			FRumble Full;
			int32 Steps = 0;
			int32 Left = 0;

			FRumble Now() const;
		};

		std::array<FShake, ControllerCount> Shakes;
	};
}
