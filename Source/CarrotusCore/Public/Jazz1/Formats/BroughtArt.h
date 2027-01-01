#pragma once

#include "Foundation/Colour.h"
#include "Jazz1/Formats/Sprites.h"

#include <vector>

namespace Carrotus::Jazz1
{
	/** The pictures of the things a level has from other worlds. They stay in the colours of theirs. */
	struct FBroughtArt
	{
		/** As many worlds as their colours have room beside those of a level and its players. */
		static constexpr std::size_t MostWorlds = 12;

		struct FPicture
		{
			/** The sprite it is in this level. */
			std::size_t Number = 0;
			FSprite Sprite;
			uint8 EdgeColumns = 0;
			uint8 EdgeRows = 0;
			/** By which of Colours it is painted. */
			std::size_t World = 0;
		};

		std::vector<FPicture> Pictures;
		std::vector<FColourSet> Colours;

		/** Puts them with the sprites a level is played with. */
		CARROTUSCORE_API void PutInto(FSpriteSet& Set) const;
	};
}
