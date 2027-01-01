#pragma once

#include "Foundation/Types.h"
#include "Library/Editions.h"
#include "Library/GameFolder.h"

#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace Carrotus
{
	/** An edition the player has: its program, and the folder beside it that holds its files. */
	struct FInstalledEdition
	{
		EEdition Edition = EEdition::Jazz1;
		std::filesystem::path Program;

		/** What the player's mods and own files put in the place of its content, where they do. */
		std::shared_ptr<const Mods::FModFiles> Mods;

		std::filesystem::path Folder() const { return Program.parent_path(); }
		/** Its files as they are to be read. */
		FGameFolder Files() const { return FGameFolder(Folder(), Mods); }
	};

	/** A folder that holds one of the games but cannot be played from. */
	struct FUnusableCopy
	{
		std::filesystem::path Folder;
		EGame Game = EGame::Jazz1;
		/** The files it lacks; none when its program is of a release the port does not know, or changed. */
		std::vector<std::string> MissingFiles;
	};

	/** What the player has of the games: one copy of each edition, in the editions' order, and what was passed over. */
	struct FGameLibrary
	{
		std::vector<FInstalledEdition> Editions;
		std::vector<FUnusableCopy> Unusable;

		CARROTUSCORE_API const FInstalledEdition* Find(EEdition Edition) const;
		bool HasEverything() const { return Editions.size() == static_cast<std::size_t>(EditionCount); }
	};

	/** How many folders below one it is given the search goes. */
	inline constexpr int32 SearchDepth = 4;

	/**
	 * Looks for the games in each folder and those below it, the first folder's copy of an edition kept, and stops once
	 * every edition is found. A folder with one of the games is told by the files only that game has, and the edition by its
	 * program's contents, whatever either is called; no other file is read, so the search is quick.
	 */
	CARROTUSCORE_API FGameLibrary FindGames(std::span<const std::filesystem::path> Folders, int32 Depth = SearchDepth);

	/**
	 * Looks where the games can be on this computer: the port's own Games folder, the folders the player pointed it to, and
	 * where GOG installed them.
	 */
	CARROTUSCORE_API FGameLibrary FindGames(const std::filesystem::path& GamesFolder, std::span<const std::filesystem::path> PlayerFolders);
}
