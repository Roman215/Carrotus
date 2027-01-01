#pragma once

#include "Library/GameLibrary.h"

#include <filesystem>
#include <map>
#include <string>

namespace Carrotus
{
	class IGameProgram;

	/** The games the player has: in the port's Games folder, in the folders they pointed it to, or where GOG installed them. */
	class FPlayersGames
	{
	public:
		/** The program outlasts it. */
		CARROTUSCORE_API FPlayersGames(IGameProgram& InProgram, std::filesystem::path InGamesFolder);

		const FGameLibrary& Library() const { return Found; }
		/** The port's own folder for games. */
		const std::filesystem::path& GamesFolder() const { return Folder; }

		/** Looks everywhere again; true when some edition can be played. */
		CARROTUSCORE_API bool Refresh();

		/** The player pointed the port to a folder: kept among those it looks in when it holds an edition that was missing. */
		CARROTUSCORE_API bool AddFolder(const std::filesystem::path& Added);

		/** Puts what stands in for the games' content in a folder into its place, by the player's settings, for the games that begin from now on. */
		CARROTUSCORE_API void TakeMods(const std::filesystem::path& ModsFolder);
		/** Tells the log which of these files could not be used, each once. */
		CARROTUSCORE_API void TellOfMods();

		/** What to tell a player who has none of them. */
		CARROTUSCORE_API std::string TextOfMissing() const;

	private:
		IGameProgram& Program;
		const std::filesystem::path Folder;
		FGameLibrary Found;
		/** How many of each game's files the log has been told of. */
		std::map<EEdition, int32> Told;
	};
}
