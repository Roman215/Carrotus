#include "Jazz2/Picture/ViewContext.h"

namespace Carrotus::Jazz2
{
	void AddWater(const FViewContext& C)
	{
		FFrameWater& Water = C.View().Water;
		Water.bShown = C.State.WaterLevel != FPlayState::NoWater;
		Water.Layer = C.LayerOf(ViewLayer::Things);
		Water.Surface = C.State.WaterLevel;
		Water.Steps = C.State.Steps;
		Water.Colours = C.Colours.Find(EColours::Glint);
	}
}
