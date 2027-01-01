#include "Shell/PlayersGames.h"

#include "Foundation/PathText.h"
#include "Mods/ModFiles.h"
#include "Mods/PlayersMods.h"
#include "Shell/GameProgram.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <utility>

namespace Carrotus
{
	namespace
	{
		std::filesystem::path PathOfText(const std::string& Utf8) { return std::u8string(Utf8.begin(), Utf8.end()); }

		/** A copy that was seen but cannot be played, and why. */
		std::string TextOf(const FUnusableCopy& Copy)
		{
			const std::string Where = std::string(Copy.Game == EGame::Jazz1 ? "Jazz Jackrabbit" : "Jazz Jackrabbit 2") + " is in " + PathText(Copy.Folder);
			if (Copy.MissingFiles.empty())
			{
				return Where + ", but its program is a version Carrotus does not know, or was changed by a patch.";
			}
			std::string Files;
			for (const std::string& File : Copy.MissingFiles)
			{
				Files += (Files.empty() ? "" : ", ") + File;
			}
			return Where + ", but these files are missing: " + Files;
		}
	}

	FPlayersGames::FPlayersGames(IGameProgram& InProgram, std::filesystem::path InGamesFolder) : Program(InProgram), Folder(std::move(InGamesFolder)) {}

	bool FPlayersGames::Refresh()
	{
		const auto Began = std::chrono::steady_clock::now();
		std::vector<std::filesystem::path> Folders;
		for (const std::string& Each : Program.Settings().GameFolders)
		{
			Folders.push_back(PathOfText(Each));
		}
		Found = FindGames(Folder, Folders);
		if (Found.Editions.empty())
		{
			return false;
		}
		const auto Milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - Began).count();
		Program.Tell(ETold::Note, "Games found: " + std::to_string(Found.Editions.size()) + " in " + std::to_string(Milliseconds) + " ms");
		for (const FInstalledEdition& Edition : Found.Editions)
		{
			const FEdition& Known = EditionOf(Edition.Edition);
			Program.Tell(ETold::Note, std::string(Known.Title) + " (" + std::string(Known.Version) + "): " + PathText(Edition.Folder()));
		}
		return true;
	}

	bool FPlayersGames::AddFolder(const std::filesystem::path& Added)
	{
		const FGameLibrary There = FindGames(std::array{Added});
		if (std::ranges::none_of(There.Editions, [this](const FInstalledEdition& Edition) { return Found.Find(Edition.Edition) == nullptr; }))
		{
			return false;
		}
		FPlayerSettings Settings = Program.Settings();
		const std::u8string Name = Added.u8string();
		Settings.GameFolders.emplace_back(Name.begin(), Name.end());
		Program.ChangeSettings(Settings);
		return Refresh();
	}

	void FPlayersGames::TakeMods(const std::filesystem::path& ModsFolder)
	{
		Told.clear();
		for (FInstalledEdition& Edition : Found.Editions)
		{
			Edition.Mods = Mods::FModFiles::Gather(Mods::FoldersFor(Edition.Edition, ModsFolder, Program.Settings().ModOptions));
		}
	}

	void FPlayersGames::TellOfMods()
	{
		for (const FInstalledEdition& Edition : Found.Editions)
		{
			int32& Count = Told[Edition.Edition];
			if (Edition.Mods == nullptr || Edition.Mods->NoteCount() == Count)
			{
				continue;
			}
			const std::vector<std::string> Notes = Edition.Mods->Notes();
			for (; Count < static_cast<int32>(Notes.size()); ++Count)
			{
				Program.Tell(ETold::Warning, "Not used: " + Notes[static_cast<std::size_t>(Count)]);
			}
		}
	}

	std::string FPlayersGames::TextOfMissing() const
	{
		std::string Text = "Carrotus needs your own copy of at least one of these games, and found none:";
		for (const FEdition& Edition : KnownEditions())
		{
			Text += "\n    " + std::string(Edition.Title) + " (" + std::string(Edition.Version) + ")";
		}
		for (const FUnusableCopy& Copy : Found.Unusable)
		{
			Text += "\n\n" + TextOf(Copy);
		}
		return Text;
	}
}
