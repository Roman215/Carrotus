#pragma once

#include "Jazz1/Formats/MenuPictures.h"
#include "Jazz1/Play/Play.h"
#include "Jazz2/Play/FirstJazz.h"

namespace Carrotus::Guests
{
	/** Puts the pictures of his moves in the places of the second game's poses. Play counts the pictures of some poses, so that they have as many as its own Jazz has. */
	void PaintPoses(const Jazz1::FPlayWorld& Level, const Jazz2::FAnimationSet& SecondJazz, std::size_t FirstColour, Jazz2::FFirstJazz& Jazz);
	/** The pictures of the first game's difficulties, but for the last, which the second does not have. */
	void PaintPortraits(const Jazz1::FMenuPictures& Pictures, Jazz2::FFirstJazz& Jazz);
	/** What the first game's weapons fire, and how it bursts. */
	void PaintArms(const Jazz1::FPlayWorld& Level, uint8 BlastAnimation, std::size_t FirstColour, Jazz2::FFirstJazz& Jazz);
	/** Of 64 shades. */
	FColour InAllShades(const FColour& Colour);
}
