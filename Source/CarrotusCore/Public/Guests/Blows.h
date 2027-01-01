#pragma once

#include "Jazz1/Play/ObjectState.h"

#include <array>

namespace Carrotus::Guests
{
	/** The kicks and stomps with which a rabbit of the second game meets the things of the first. */
	struct FBlows
	{
		/** Whether one was under way at any time of the latest step. */
		bool bStrikes = false;
		/** They are counted, and each lands on a thing once. */
		int32 Number = 0;
		std::array<int32, Jazz1::ObjectCount> StruckBy{};
		/** Until this step nothing comes of touching what was struck. */
		std::array<int32, Jazz1::ObjectCount> SafeUntil{};

		void Follow(bool bStrikesNow)
		{
			Number += bStrikesNow && !bStrikes ? 1 : 0;
			bStrikes = bStrikesNow;
		}
	};
}
