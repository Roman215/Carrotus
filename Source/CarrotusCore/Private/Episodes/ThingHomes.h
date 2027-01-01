#pragma once

#include "Episodes/LevelBuild.h"
#include "ThingCarrier.h"

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>

namespace Carrotus::Episodes
{
	/** Gives a level the sprites and the colours of a world; false where the player does not have them. */
	bool FindArt(const FGameFolder& Folder, int32 World, FWorldlyLevel& Of);

	/** The levels that things come from, each read once. */
	class FThingHomes
	{
	public:
		/** Where the files of an edition lie; nothing for one the player does not have. */
		using FFolders = std::function<std::optional<FGameFolder>(EEdition Edition)>;

		explicit FThingHomes(FFolders InFolders) : Folders(std::move(InFolders)) {}

		/** Nothing where the player has no such level. */
		const FWorldlyLevel* Find(const FGameLevel& Named);

	private:
		FFolders Folders;
		std::map<std::string, std::unique_ptr<FWorldlyLevel>> Homes;
	};
}
