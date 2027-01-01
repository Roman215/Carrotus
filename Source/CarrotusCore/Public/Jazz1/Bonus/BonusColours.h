#pragma once

#include "Jazz1/Bonus/Bonus.h"

namespace Carrotus::Jazz1
{
	/** The colours of a bonus stage step after step: some go round, and all of them fade. */
	class FBonusColours
	{
	public:
		void Begin(const FBonusWorld& World);
		/** The colours of a step in which the stage went on, or only waited for the fade that ends it. */
		void Step(const FBonusState& State, bool bGoesOn);
		/** What the screen shows, in 256 shades. */
		FColourSet Shown() const;

	private:
		void GoRound(std::size_t First);
		void Fade(const FBonusState& State, uint16 Step);

		FColourSet Stage{};
		FColourSet Live{};
		FColourSet Goal{};
		FColourSet Screen{};
		bool bFades = false;
		bool bHasGuest = false;
	};
}
