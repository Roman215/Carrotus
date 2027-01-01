#include "Mods/PlayersMods.h"

#include "OwnFolders.h"

#include <algorithm>
#include <system_error>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr std::string_view AllMods = "Mods";
		constexpr std::string_view OwnFiles = "Assets";
		constexpr std::string_view PutOut = "original";
	}

	bool FModOptions::IsOn(const std::string& Mod) const { return std::ranges::find(Off, Mod) == Off.end(); }

	void FModOptions::Turn(const std::string& Mod)
	{
		if (std::erase(Off, Mod) == 0)
		{
			Off.push_back(Mod);
		}
	}

	std::filesystem::path FolderOfMods(const std::filesystem::path& Player) { return Player / PathOf(AllMods); }

	std::filesystem::path FolderOfMod(const std::filesystem::path& Player, const std::string& Mod, EEdition Game)
	{
		return FindIn(FolderOfMods(Player) / PathOf(Mod), EditionOf(Game).Key);
	}

	std::filesystem::path FolderOfOwnFiles(const std::filesystem::path& Player, EEdition Game) { return Player / PathOf(OwnFiles) / PathOf(EditionOf(Game).Key); }

	std::filesystem::path FolderPutOut(const std::filesystem::path& Player, EEdition Game) { return FolderOfOwnFiles(Player, Game) / PathOf(PutOut); }

	std::vector<std::string> NamesOfMods(const std::filesystem::path& Player)
	{
		std::vector<std::string> Names;
		std::error_code Error;
		for (std::filesystem::directory_iterator It(FolderOfMods(Player), Error), End; !Error && It != End; It.increment(Error))
		{
			std::error_code Unreadable;
			const std::u8string Name = It->path().filename().u8string();
			if (It->is_directory(Unreadable) && !Name.starts_with(u8'.'))
			{
				Names.emplace_back(Name.begin(), Name.end());
			}
		}
		std::ranges::sort(Names, {}, [](const std::string& Name) { return std::pair(InSmall(Name), Name); });
		return Names;
	}

	std::vector<std::filesystem::path> FoldersFor(EEdition Game, const std::filesystem::path& Player, const FModOptions& Options)
	{
		std::vector<std::filesystem::path> Folders;
		if (Player.empty())
		{
			return Folders;
		}
		for (const std::string& Mod : NamesOfMods(Player))
		{
			if (Options.IsOn(Mod))
			{
				Folders.push_back(FolderOfMod(Player, Mod, Game));
			}
		}
		if (Options.bOwnFiles)
		{
			Folders.push_back(FolderOfOwnFiles(Player, Game));
		}
		return Folders;
	}
}
