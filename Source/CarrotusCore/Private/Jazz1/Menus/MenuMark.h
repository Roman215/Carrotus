#pragma once

#include "Jazz1/Formats/Font.h"
#include "Presentation/ColouredPicture.h"

#include <string>

namespace Carrotus
{
	class FUpdateCheck;
}

namespace Carrotus::Jazz1
{
	/** The port's mark as the main menu has it: below it the version, in the menus' own letters. */
	class FMenuMark
	{
	public:
		/** As it is in the next step. The menu's colours have 64 shades. */
		void Step(FUpdateCheck& Updates, const FFont& Font, const FColourSet& MenuColours);

		/** Number 0 is clear. */
		const FColouredPicture& Picture() const { return Shown; }

	private:
		void Write(const FFont& Font);

		std::string Line;
		FColouredPicture Shown;
		/** The mark's own colours while it does not shine. */
		FColourSet Plain{};
		int32 Steps = 0;
	};
}
