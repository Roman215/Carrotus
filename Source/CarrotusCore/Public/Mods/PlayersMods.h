#pragma once

#include "Foundation/Types.h"
#include "Library/Editions.h"

#include <filesystem>
#include <string>
#include <vector>

/** Where the player's folder has mods and files of their own, and what is put out for them. */
namespace Carrotus::Mods
{
	/** Which of what stands in for the games' content does so. A mod that is new does. */
	struct FModOptions
	{
		bool bOwnFiles = true;
		/** The names of those that are off. */
		std::vector<std::string> Off;

		bool IsOn(const std::string& Mod) const;
		void Turn(const std::string& Mod);

		bool operator==(const FModOptions&) const = default;
	};

	/** Of a mod, or of all, the folder with what stands in for one game's content. */
	CARROTUSCORE_API std::filesystem::path FolderOfMod(const std::filesystem::path& Player, const std::string& Mod, EEdition Game);
	CARROTUSCORE_API std::filesystem::path FolderOfMods(const std::filesystem::path& Player);
	/** The player's own files for a game, which count more than any mod's. */
	CARROTUSCORE_API std::filesystem::path FolderOfOwnFiles(const std::filesystem::path& Player, EEdition Game);
	/** What a game has, put out for the player. */
	CARROTUSCORE_API std::filesystem::path FolderPutOut(const std::filesystem::path& Player, EEdition Game);

	/** The mods there are, in the order of their names, large letters as small ones. */
	CARROTUSCORE_API std::vector<std::string> NamesOfMods(const std::filesystem::path& Player);
	/** The folders whose files stand in for a game's, the one that counts most last. */
	CARROTUSCORE_API std::vector<std::filesystem::path> FoldersFor(EEdition Game, const std::filesystem::path& Player, const FModOptions& Options);
}
