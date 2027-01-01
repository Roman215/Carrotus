#pragma once

#include "Jazz1/Picture/LevelPicture.h"
#include "Jazz1/Picture/PictureContext.h"
#include "Jazz1/Picture/WaterPicture.h"
#include "Presentation/ThingsByKey.h"

namespace Carrotus::Jazz1
{
	/** All that a step of play shows in the level, and the blocks it goes behind over it again. Before is the frame of the step before, if one leads here. */
	void AddObjects(const FPictureContext& C, const FLevelPicture& Level, FWaterPicture& Water, const FFrame* Before, const FThingsByKey& StepBefore);
	void AddBossBar(const FPictureContext& C, FWaterPicture& Water);
}
