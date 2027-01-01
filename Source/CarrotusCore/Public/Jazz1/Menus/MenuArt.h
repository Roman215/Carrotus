#pragma once

#include "Jazz1/Formats/Font.h"
#include "Jazz1/Formats/MenuPictures.h"
#include "Jazz1/Formats/MenuWords.h"
#include "Library/GameFolder.h"

#include <array>

namespace Carrotus::Jazz1
{
	/** An episode as the menu offers it. */
	struct FEpisode
	{
		/** The world it begins in and its first bonus stage; the last episode is nothing but bonus stages. */
		int16 FirstWorld = 0;
		int16 FirstBonusStage = 0;
		/** The world it ends in: the third, or one more after that which lies apart. */
		int16 LastWorld = 0;
		/** The player's copy has it. */
		bool bIsThere = false;
	};

	/** What the menus are made of. */
	struct FMenuArt
	{
		static constexpr std::size_t EpisodeCount = FMenuWords::EpisodeCount;
		static constexpr std::size_t BonusEpisode = EpisodeCount - 1;

		FMenuPictures Pictures;
		FMenuWords Words;
		FFont Font;
		/** Of the way to another planet. */
		FFont TravelFont;
		std::array<FEpisode, EpisodeCount> Episodes{};
	};

	CARROTUSCORE_API TResult<FMenuArt> LoadMenuArt(const FGameFolder& Folder, std::span<const uint8> Program);
}
