#include "Portrait.h"

#include "Jazz2/Mods/Look.h"
#include "Jazz2/Picture/PlainPicture.h"

#include <algorithm>

namespace Carrotus::Guests
{
	Jazz1::FGuestPortrait PortraitOf(const Jazz2::FAnimationSet& Faces, int32 Character, uint8 White)
	{
		Jazz2::FPlainPicture Picture = PlainPictureOf(Faces, Jazz2::FaceOf(Character));
		std::ranges::replace(Picture.Pixels, Jazz2::SpriteWhite, White);
		return {Picture.Width, Picture.Height, std::move(Picture.Pixels)};
	}
}
