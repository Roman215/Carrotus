#pragma once

#include "Guests/FirstThings.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Jazz2/Play/FirstJazz.h"

#include <memory>

namespace Carrotus::Guests
{
	/** World is a level with nothing but what its things need, its own pictures are in Colours, and Sounds are what it names. */
	std::shared_ptr<const FFirstThings> MakeFirstThings(Jazz1::FPlayWorld World, const FColourSet& Colours, const Jazz1::FSoundSet& Sounds, std::vector<FFirstThings::FPlaced> Placed);

	/** The number of their first sample among those of the second game, which it keeps free for them: behind all of its own and those of the first game's Jazz. */
	std::size_t FirstSampleOfThings(const Jazz2::FAnimationLibrary& Library, const Jazz2::FFirstJazz* Jazz);
	/** Behind all of the second game's own. */
	std::size_t FirstSampleOfOthers(const Jazz2::FAnimationLibrary& Library);

	/** Values of 8 bits become ones of 16. */
	Jazz2::FSample InSixteenBits(const Jazz1::FWave& Wave);
}
