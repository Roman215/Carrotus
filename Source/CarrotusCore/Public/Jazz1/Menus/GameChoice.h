#pragma once

#include "Jazz1/Menus/Menus.h"
#include "Jazz1/Play/PlayState.h"
#include "Shell/GameEntry.h"

#include <optional>
#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/** The game a player wants to begin. */
	struct FGameChoice
	{
		/** What lies beyond the game's own episodes. */
		static constexpr int32 OtherGames = static_cast<int32>(FMenuArt::EpisodeCount);
		static constexpr int32 Stages = OtherGames + 1;
		static constexpr int32 More = Stages + 1;

		EDifficulty Difficulty = EDifficulty::Medium;
		int32 Episode = 0;
		/** Where the episode begins, and the first of its bonus stages. */
		int16 World = 0;
		int16 BonusStage = 0;
		/** Another than the first where it is a stage the player has seen before. */
		int32 Level = 0;

		/** No levels at all, but all the bonus stages one after another. */
		bool IsBonusOnly() const { return Episode == static_cast<int32>(FMenuArt::BonusEpisode); }

		/** The player wants to see what other games have. */
		bool IsElsewhere() const { return Episode == OtherGames; }
		/** Or where they have been. */
		bool IsAmongStages() const { return Episode == Stages; }
		/** Or what players have made. */
		bool IsAmongMore() const { return Episode == More; }

		/** One of those, by its name in Episodes::NameOf: then nothing of the above counts but the difficulty. */
		std::string Own;
		/** It is a level of one, and nothing follows it. */
		bool bOneLevel = false;

		/** The player did not want to begin the episode but to see its end. */
		bool bShowsEnding = false;
	};

	/** The scene an episode ends with. */
	CARROTUSCORE_API std::string EndingOf(int32 Episode);

	/** Pictures for the lines that lead beyond the episodes; one without a picture is not there. */
	struct FWaysBeyond
	{
		const FColouredPicture* Stages = nullptr;
		const FColouredPicture* OtherGames = nullptr;
		const FColouredPicture* More = nullptr;
	};

	/** Asks for a difficulty and an episode, from the main menu on; nothing where the player goes back. The menu has to be shown again. */
	CARROTUSCORE_API TScript<std::optional<FGameChoice>> ChooseGame(FMenus& Menus);

	/** The two questions by themselves. The first is asked beside whoever Pictures shows. */
	CARROTUSCORE_API TScript<std::optional<EDifficulty>> ChooseDifficulty(FMenus& Menus, const FDifficultyPictures& Pictures);
	CARROTUSCORE_API TScript<std::optional<FGameChoice>> ChooseEpisode(FMenus& Menus, EDifficulty Difficulty, FWaysBeyond Beyond = {});

	/** Asks for one of the other games' episodes, or of those that players have made, of which there is one at least, in a window like that of the own. */
	TScript<std::optional<std::size_t>> ChooseOtherEpisode(FMenus& Menus, std::span<const FOtherEpisode> Episodes, std::string Title);
}
