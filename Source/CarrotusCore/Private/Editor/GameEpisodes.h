#pragma once

#include "Episodes/OwnLevel.h"
#include "Library/GameLibrary.h"

#include <string>
#include <vector>

namespace Carrotus
{
	class FPlanets;
}

namespace Carrotus::Editor
{
	/** A level in an episode of one of the games. */
	struct FGameStage
	{
		/** What its copy is called: a file's name. */
		std::string Key;
		Episodes::FLevelHead Head;
	};

	/** Levels of an episode that lie in one world. */
	struct FGameWorld
	{
		std::string Name;
		std::vector<FGameStage> Stages;
	};

	struct FGameEpisode
	{
		EEdition Edition = EEdition::Jazz1;
		/** Its number in the first game, its file in the second. */
		std::string Key;
		std::string Name;
		/** The file of the level it begins with. */
		std::string FirstLevel;
	};

	/** The episodes of an edition as its menus have them. */
	std::vector<FGameEpisode> ListEpisodes(const FInstalledEdition& Installed);
	/** All levels one comes to in one, in the order they are played in; a secret level stands behind the one that leads to it. */
	std::vector<FGameWorld> ReadWorlds(const FInstalledEdition& Installed, const FGameEpisode& Episode, const FPlanets& Planets);
	/** Every level there is, by the names of the files. */
	std::vector<Episodes::FGameLevel> AllLevels(const FInstalledEdition& Installed);
	/** Every song. */
	std::vector<std::string> AllSongs(const FGameFolder& Folder, EGame Game);
}
