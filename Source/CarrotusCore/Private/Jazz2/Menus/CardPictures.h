#pragma once

#include "Jazz2/Mods/Card.h"
#include "MenuStage.h"

namespace Carrotus::Jazz2
{
	inline constexpr int32 FullLightOfCard = 32;
	/** The names of the rabbits go dark in so many pictures. */
	inline constexpr int32 DarkestName = 4;

	/** One of a card's pictures, as ShowScaled shows it, in a light of 32; a figure that somebody plays in the colours they wear. */
	FFrameItem* ShowCard(const FDrawContext& C, const FCard& Card, const FCard::FShown& Shown, int32 Number, int32 X, int32 Y, int32 Zoom, int32 Light = FullLightOfCard);
	void ShowFigure(const FDrawContext& C, const FCard& Card, uint32 Worn, int32 X, int32 Y, int32 Zoom);
	/** Its name about X, Y, darker the larger Dark is: as it was painted, or in letters that take no more room than there is. */
	void ShowCardName(FMenuStage& Stage, const FCard& Card, int32 X, int32 Y, int32 Zoom, int32 Dark, int32 Room);
}
