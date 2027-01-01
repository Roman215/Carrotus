#pragma once

#include "Presentation/Frame.h"

namespace Carrotus
{
	/** What is done to a finished picture on its way to the window. A plain one goes there as it is. */
	struct FPictureLook
	{
		/** The steps of slanting and round lines are made smooth. */
		bool bSmooths = false;
		/** What shines does so beyond itself. */
		bool bGlows = false;
		/** As on a monitor with a picture tube. */
		bool bIsOnTube = false;
		/** What shines lights up what is around it. */
		bool bLights = false;

		bool IsPlain() const { return !bSmooths && !bGlows && !bIsOnTube && !bLights; }
	};

	/** What a game shows at a moment: its latest step, and how far time is on the way to it from the one before. */
	struct FFrameShown
	{
		const FFrame& Latest;
		/** None where everything is at once where the latest step has it. */
		const FFrame* Previous = nullptr;
		double Alpha = 1.0;
		const FImageSheet& Sheet;
		/** Another number stands for another sheet. */
		uint32 SheetNumber = 0;
		FPictureLook Look;
	};
}
