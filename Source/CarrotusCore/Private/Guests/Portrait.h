#pragma once

#include "Jazz1/Play/Guest.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Picture/PlayImages.h"

namespace Carrotus::Guests
{
	/** The face that turns beside a rabbit's lives in the second game, as it looks first. Its white gets the number White. */
	Jazz1::FGuestPortrait PortraitOf(const Jazz2::FAnimationSet& Faces, int32 Character, uint8 White = Jazz2::SpriteWhite);
}
