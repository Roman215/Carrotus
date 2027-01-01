#pragma once

#include "Jazz1/Dice.h"
#include "Jazz1/Menus/MenuPage.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** What moves behind the menus: a pattern of rings, laid twice over itself, each on a way of its own. */
	class FMenuBackground
	{
	public:
		/** Makes the pattern, a little different each time. */
		void Begin(FDice& Dice);
		/** The next picture of it, every other row of the screen, into Page: only where Covered has nothing else to show. */
		void Draw(FMenuPage& Page, const FMenuPage& Covered);

	private:
		static constexpr int32 PatternWidth = 256;

		std::vector<int8> Pattern = std::vector<int8>(std::size_t{PatternWidth} * PatternWidth);
		int16 Time = 0;
	};
}
