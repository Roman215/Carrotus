#pragma once

#include "Mods/PlayersMods.h"

#include <filesystem>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Mods
{
	inline std::filesystem::path PathOf(std::string_view Text) { return std::u8string(Text.begin(), Text.end()); }

	inline std::string TextOf(const std::filesystem::path& Path)
	{
		const std::u8string Text = Path.u8string();
		return {Text.begin(), Text.end()};
	}

	inline std::string InSmall(std::string_view Text)
	{
		std::string Out(Text);
		for (char& Letter : Out)
		{
			Letter = Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter - 'A' + 'a') : Letter;
		}
		return Out;
	}

	/** Where a file or folder of this name, "levels/pond.txt" for one, lies in a folder, whatever its capitals: people write them as Windows lets them. As it is named where there is none. */
	std::filesystem::path FindIn(const std::filesystem::path& Folder, std::string_view Name);

	/** Whether somebody's text can name a file in one folder, and nothing beside or above it. */
	inline bool IsFileName(std::string_view Text)
	{
		constexpr std::string_view Forbidden = "/\\:*?\"<>|";
		return !Text.empty() && Text.find_first_not_of('.') != std::string_view::npos && Text.find_first_of(Forbidden) == std::string_view::npos;
	}

	/** The first of "My Mod", "My Mod 2" and so on that is not taken. */
	inline std::string FreeName(const std::string& First, const std::function<bool(const std::string&)>& IsTaken)
	{
		std::string Name = First;
		for (int32 Number = 2; IsTaken(Name); ++Number)
		{
			Name = First + " " + std::to_string(Number);
		}
		return Name;
	}

	/** Where the player keeps something they made that has a folder of its own, where a mod has such things, and the file one is told by. */
	struct FOwnKind
	{
		std::string_view Own;
		std::string_view InMod;
		std::string_view File;
	};

	inline std::filesystem::path FolderOf(const FOwnKind& Kind, const std::filesystem::path& Player) { return Player / PathOf(Kind.Own); }
	inline std::filesystem::path FolderOf(const FOwnKind& Kind, const std::filesystem::path& Player, const std::string& Mod)
	{
		return FindIn(FolderOfMods(Player) / PathOf(Mod), Kind.InMod);
	}

	/**
	 * The folders of all there are, by their names whatever order the system tells them in: the player's own, and those of the mods that
	 * are on. Of two with the same name the player's counts, or else that of the last mod.
	 */
	std::vector<std::filesystem::path> FindFolders(const FOwnKind& Kind, const std::filesystem::path& Player, const FModOptions& Options);
}
