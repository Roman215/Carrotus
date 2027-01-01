#pragma once

#include "Mods/ModFiles.h"
#include "Mods/PutOut.h"

#include <memory>
#include <set>

namespace Carrotus::Mods
{
	/** Some of the player's own files on their way into a mod. */
	struct FToShare
	{
		std::filesystem::path From;
		std::filesystem::path To;
		/** What the game has in their place. */
		std::function<std::vector<FContentPart>()> Content;
		/** The game's folder, whose whole files other whole files stand in for; none where only parts of a game's are replaced. */
		std::filesystem::path Game;
		/** Files that are the player's work from the first line to the last, and go into the mod as they are. */
		std::vector<std::string> Whole;
		/** A file that goes along as it is once there is anything to go with. */
		std::string Along;
		/** Its pictures can have any colours: they are not seen in those of the game. */
		bool bOwnColours = false;
	};

	/** The player's own files for a game. */
	CARROTUSCORE_API FToShare ToShare(const FInstalledEdition& Installed, const std::filesystem::path& Player, const std::string& Mod);

	/**
	 * Makes a mod of the player's own files that has nothing of the games' in it: of pictures and colours only what is otherwise than there, of
	 * words only the lines, of sounds and songs those that are not the games'.
	 */
	class FSharing
	{
	public:
		CARROTUSCORE_API explicit FSharing(std::vector<FToShare> All);

		const FPartsWork& Work() const { return Parts; }
		CARROTUSCORE_API std::optional<FError> Failure() const;
		/** The files the mod has. None where nothing was otherwise than in the games, and then there is no mod. */
		CARROTUSCORE_API std::size_t Written() const;
		/** The files that are not in it, and why; known when the work is over. */
		CARROTUSCORE_API std::vector<std::string> LeftOut() const;

	private:
		/** One folder of them. */
		class FFolder
		{
		public:
			explicit FFolder(FToShare InWhat);

			/** What the game has in the files' place; nothing to look at where there are no files. */
			std::vector<FContentPart> Content() const { return Own ? What.Content() : std::vector<FContentPart>(); }
			void Take(const FContent& Content);
			/** What the game's content has no name for: whole files, and those with a name that is wrong. */
			void TakeRest();

			const FToShare What;
			const std::shared_ptr<const FModFiles> Own;
			FFilesOut Files;

		private:
			void TakeInOwnColours(const std::string& Name, const FGamePicture& Picture);
			void TakeOther(const FContentFile& Game);
			void TakeWholeFiles();
			/** Whether the player has files for a name, which the game knows. */
			bool IsThere(const std::string& Name);

			/** The player's names that the game has too. */
			std::set<std::string> Known;
			std::mutex KnownLock;
		};

		std::vector<std::unique_ptr<FFolder>> Folders;
		FPartsWork Parts;
	};
}
