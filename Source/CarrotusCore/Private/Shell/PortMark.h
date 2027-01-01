#pragma once

#include "Library/Editions.h"
#include "Presentation/ColouredPicture.h"

#include <string>

namespace Carrotus
{
	class FUpdateCheck;

	/** The port's own name in the manner of a game's, for its title. Number 0 is clear, and PortMarkColours tells how many it has. */
	FColouredPicture PortMarkFor(EGame Game);
	inline constexpr uint8 PortMarkColours = 0x40;
	/** What stands below it: the version that runs, or that a newer one is out. */
	std::string LineOfPortMark(FUpdateCheck& Updates);
	/** Colours as they are, or brighter now and then for a mark that has news. */
	FColourSet Shining(FColourSet Colours, int32 Step);
}
