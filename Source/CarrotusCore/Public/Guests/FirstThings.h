#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Play/Play.h"
#include "Jazz2/Formats/AnimationLibrary.h"

#include <vector>

namespace Carrotus::Guests
{
	/** The things of the first game that a level of the second has, with all of their game that it takes to play them. */
	struct FFirstThings
	{
		/** One of them, by the tile it is in and the number of its event in World. */
		struct FPlaced
		{
			int32 TileX = 0;
			int32 TileY = 0;
			uint8 Number = 0;
		};

		/** The number of Set among those of the second game, which has none of it. */
		static constexpr int32 SetNumber = 0x7e;

		/** A level of the first game with nothing in it. Its view is the one of the level they are in. */
		Jazz1::FPlayWorld World;
		std::vector<FPlaced> Placed;
		/** Every sprite of World in the order of their numbers, and every sound, as the second game has its own. */
		Jazz2::FAnimationSet Set;
		/** Each of the worlds they are from has its own colours; which of these a sprite is painted in, by its number. */
		std::vector<FColourSet> Colours;
		std::vector<uint8> ColoursOf;
	};
}
