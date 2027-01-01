#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/** What the menus say, and the names new high scores start with. The game keeps them in its program. */
	struct FMenuWords
	{
		static constexpr std::size_t EpisodeCount = 11;
		static constexpr std::size_t DifficultyCount = 4;

		std::string MusicFile;

		std::string Yes;
		std::string No;

		std::string ErrorTitle;
		std::string WriteProtected;
		std::string ScoresNotWritten;

		std::string ScoresTitle;
		std::string ScoresName;
		std::string ScoresEpisode;
		std::string ScoresScore;
		std::string Cheated;
		std::string Point;
		std::string Millions;
		std::array<std::string, 10> FirstNames;

		std::string LoadTitle;
		std::string EmptySlot;
		std::string BackToMenu;

		std::string DifficultyTitle;
		std::array<std::string, DifficultyCount> Difficulties;

		std::string EpisodesTitle;
		/** The key of each. */
		std::string EpisodeKeys;
		std::array<std::string, EpisodeCount> Episodes;
		std::string NotAvailableTitle;
		std::array<std::string, 3> NotAvailable;

		/** Put together: "loading", the planet, " level ", a number. Some worlds have a word of their own. */
		std::string Loading;
		std::string BossPlanet;
		std::string BossLevel;
		std::string Level;
		std::string LevelOne;
		std::string LevelTwo;
		std::string LevelThree;
		std::string SecretLevel;
		std::string BonusLevel;
		std::string SkippingLevel;
		std::string CollectAllGems;
		std::array<std::string, 7> Numbers;

		std::string Approaching;
		std::string PlaySaveTitle;
		std::string PlayLoadTitle;
		std::string BackToGame;

		std::string PauseTitle;
		std::string ContinueGame;
		std::string SaveGame;
		std::string LoadGame;
		std::string Music;
		std::string SoundEffects;
		std::string SlowMotionOn;
		std::string SlowMotionOff;
		/** Low, medium and high. */
		std::array<std::string, 3> Details;
		std::string QuitGame;
		/** The title first, and last what stands under the names. */
		std::array<std::string, 9> Greetings;

		/** The sheet of sums after the bonus stages. */
		std::string SumsTitle;
		std::string StagesFinished;
		std::string TotalGems;
		std::string AverageTime;
		std::string PressAnyKey;
	};

	CARROTUSCORE_API TResult<FMenuWords> ReadMenuWords(std::span<const uint8> Program);
}
