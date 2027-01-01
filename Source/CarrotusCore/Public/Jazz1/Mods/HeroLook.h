#pragma once

#include "Jazz1/Formats/BonusStage.h"
#include "Jazz1/Formats/MenuPictures.h"
#include "Jazz1/Formats/Sprites.h"
#include "Jazz1/Sound/SoundFiles.h"
#include "Mods/OwnColours.h"

#include <map>
#include <optional>
#include <vector>

namespace Carrotus::Jazz1
{
	/** What one of the player's own characters who plays like the first game's Jazz is seen and heard with in his stead. All of it is by his name for it: only what the character brings is here. */
	struct FHeroLook
	{
		/** The numbers for colours that it brings. In levels nobody and nothing that he meets is painted in them, for it is seen through colours of its own. */
		static constexpr std::size_t FirstColour = 0x60;
		static constexpr std::size_t EndOfColours = 0xa0;
		/** The part of the panel that his face is on. */
		static constexpr int32 FaceWidth = 17;
		static constexpr int32 FaceHeight = 14;

		/** Those of the sprites that all worlds share, by their numbers. */
		std::map<std::size_t, FSprite> Sprites;
		/** The face beside the lives, row by row. */
		std::vector<uint8> OnPanel;
		/** The colours of both, in the 64 shades of the first game, and in as many as their files have. */
		Mods::FOwnColours Colours;
		Mods::FOwnColours ColoursInFull;

		/** Beside the choice of the difficulty. */
		std::optional<FDifficultyPictures> Difficulties;

		/** From behind, in the bonus stages, by the numbers of their sprites. */
		std::map<std::size_t, FBonusSprite> InStage;
		Mods::FOwnColours ColoursInStage;

		FOwnSounds Sounds;
	};

	/** Reads it from a character's files. What is wrong with one is noted there. */
	CARROTUSCORE_API TResult<FHeroLook> ReadHeroLook(const FGameFolder& Folder, const Mods::FModFiles& Files);
}
