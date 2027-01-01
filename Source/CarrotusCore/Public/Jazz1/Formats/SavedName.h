#pragma once

#include "Foundation/Types.h"

#include <string>

namespace Carrotus::Jazz1
{
	/** What a saved game is called. */
	struct FSavedName
	{
		std::string Text;
		/** The port has made it up, as the player gave none. */
		bool bIsMadeUp = false;
	};
}
