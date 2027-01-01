#pragma once

#include "Jazz2/Mods/GameArt.h"
#include "Jazz2/Picture/PlainPicture.h"
#include "Mods/OwnColours.h"

#include <memory>
#include <string>
#include <vector>

namespace Carrotus::Mods
{
	struct FCharacter;
}

namespace Carrotus::Jazz2
{
	struct FFirstJazz;

	/** What the menus show of one of the player's characters. */
	struct FCard
	{
		static constexpr std::size_t DifficultyCount = 3;

		/** What stands in the places of some of the rabbit's pictures. */
		struct FShown
		{
			std::vector<FPlainPicture> Pictures;
			/** It was painted for the menus and has their colours. If not, it is the figure as it is in play, larger. */
			bool bIsPainted = false;
		};

		/** The rabbit it plays like. */
		int32 Character = 0;
		/** In the games' own letters. */
		std::string Name;
		/** How it turns away from the player, picture by picture; a figure only stands there. */
		FShown Turning{std::vector<FPlainPicture>(1)};
		/** Its name, from bright to dark; nothing where it is to be written. */
		FShown NamePictures;
		FShown Difficulties{std::vector<FPlainPicture>(DifficultyCount)};
		/** As large as in play. */
		FPlainPicture Figure;

		/** The colours of what is painted for the menus. */
		FColourSet InMenus{};
		/** Those of play, and with them the figure's own. For who plays like the first game's Jazz they are the menus' without his. */
		FColourSet InPlay{};
		Mods::FOwnColours Own;
		std::shared_ptr<const FFirstJazz> FirstJazz;

		FColourSet ColoursOf(const FShown& Shown) const { return Shown.bIsPainted ? InMenus : Own.In(InPlay); }
		/** Those of the figure with what a player chose to wear, as FPlayer::OwnColours has it. */
		CARROTUSCORE_API FColourSet AsWorn(uint32 Worn) const;
	};

	/** Colours and library are the second game's. */
	CARROTUSCORE_API TResult<FCard> ReadCard(const FSetsColours& Colours, const FAnimationLibrary& Library, const Mods::FCharacter& Who);
	/** The same for one who plays like the first game's Jazz, as they are read from that game. */
	CARROTUSCORE_API FCard CardOf(const FSetsColours& Colours, std::shared_ptr<const FFirstJazz> Jazz, const Mods::FCharacter& Who);
}
