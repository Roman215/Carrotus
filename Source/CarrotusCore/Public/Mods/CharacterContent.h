#pragma once

#include "Library/GameLibrary.h"
#include "Mods/Characters.h"
#include "Mods/PutOut.h"
#include "Mods/Sharing.h"

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Carrotus::Mods
{
	/** A copy of each game, for the player's characters to take after its rabbits; of what the player has the edition with the most in it. */
	struct FHomes
	{
		std::optional<FInstalledEdition> First;
		std::optional<FInstalledEdition> Second;

		const std::optional<FInstalledEdition>& Of(EPlaysLike Base) const { return Base == EPlaysLike::FirstJazz ? First : Second; }
	};

	/** All that a character can bring files for, as the rabbit has it that it plays like; none where that one's game is not there. */
	CARROTUSCORE_API std::vector<FContentPart> CharacterContent(EPlaysLike Base, const FHomes& Homes);

	/** Makes a new one: a folder with all of the rabbit's, to be painted over file by file. Until then it looks and sounds like that one. */
	CARROTUSCORE_API std::unique_ptr<FPutOut> PutOutCharacter(const std::filesystem::path& Folder, std::string_view Name, EPlaysLike Base, const FHomes& Homes);

	/** One on its way into a mod, in which it has the same folder's name. */
	CARROTUSCORE_API FToShare ToShare(const FCharacter& Who, const FHomes& Homes, const std::filesystem::path& Player, const std::string& Mod);
}
