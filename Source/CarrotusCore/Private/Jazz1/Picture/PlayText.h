#pragma once

#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Picture/WaterPicture.h"

namespace Carrotus::Jazz1
{
	/** The words that stand over the play: greetings, warnings, the seconds that are left. */
	void AddMessage(const FPictureContext& C, FWaterPicture& Water);

	/** The sums at the end of a level as long as they count: the water covers them, but not the words beside them. */
	void AddCountingSums(const FPictureContext& C, FWaterPicture& Water);
	/** What stands over the water at the end of a level: the words, and the sums once they are counted. */
	void AddLevelEnd(const FPictureContext& C);
}
