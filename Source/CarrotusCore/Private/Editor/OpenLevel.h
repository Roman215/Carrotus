#pragma once

#include "Editor/Kit.h"
#include "Editor/LevelView.h"
#include "Editor/LevelWork.h"
#include "Editor/ModelLevel.h"

#include <memory>
#include <string>
#include <vector>

namespace Carrotus::Editor
{
	/** A level the editor has open, with all that the player has done to it. */
	struct FOpenLevel
	{
		/** Its file's name in the episode. */
		std::string Key;
		FModelLevel Model;
		/** Its own, since it can be brought things that no other level has. */
		std::shared_ptr<FKit> Kit;
		FLevelWork Work;
		FLevelView View;
	};

	/** What a level's page has to know of the episode and the game around it. */
	struct FSurroundings
	{
		struct FLevelName
		{
			std::string Key;
			std::string Name;
		};
		std::string Episode;
		std::vector<FLevelName> Levels;
		/** The music there is, by the names of its files. */
		std::vector<std::string> Songs;
	};
}
