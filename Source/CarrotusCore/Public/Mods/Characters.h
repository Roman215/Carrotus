#pragma once

#include "Foundation/Types.h"
#include "Mods/PlayersMods.h"

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Mods
{
	class FModFiles;

	/** The rabbit whose way a character plays, and whose pictures and voice it has where it brings none of its own. */
	enum class EPlaysLike : uint8
	{
		Jazz,
		Spaz,
		Lori,
		/** As he is in his own game. */
		FirstJazz,
	};

	/** Somebody the player can be who is of neither game: what is in a folder with a character.txt. */
	struct FCharacter
	{
		/** The folder's name, by which saved games and settings know it. */
		std::string Key;
		/** In the games' own letters. */
		std::string Name;
		EPlaysLike Base = EPlaysLike::Jazz;
		std::filesystem::path Folder;
		/** What it brings; nothing where that is only its name. */
		std::shared_ptr<const FModFiles> Files;
	};

	/** All of them. Each has a number from 1 on, as 0 stands for none. */
	class FCast
	{
	public:
		/** The player's own, and those of the mods that are on; of two folders with the same name the player's counts, or else that of the last mod. */
		CARROTUSCORE_API static FCast Find(const std::filesystem::path& Player, const FModOptions& Options);

		int32 Count() const { return static_cast<int32>(All.size()); }
		/** Nothing for 0, and for a number there is none of. */
		const FCharacter* Get(int32 Number) const { return Number >= 1 && Number <= Count() ? &All[static_cast<std::size_t>(Number) - 1] : nullptr; }
		/** That of a folder's name, in small or large letters; 0 where it is not there. */
		CARROTUSCORE_API int32 NumberOf(std::string_view Key) const;
		/** The folder's name for a number; none for 0. */
		std::string KeyOf(int32 Number) const { return Get(Number) != nullptr ? Get(Number)->Key : std::string(); }

		/** Those who play like somebody who is not there have to go. */
		CARROTUSCORE_API void LeaveOut(EPlaysLike Base);

	private:
		std::vector<FCharacter> All;
	};

	/** What a character's folder tells of it, for a new one. */
	CARROTUSCORE_API std::vector<uint8> WriteCharacter(std::string_view Name, EPlaysLike Base);
	inline constexpr std::string_view CharacterFile = "character.txt";

	/** Where the player's own are, and those of a mod. */
	CARROTUSCORE_API std::filesystem::path FolderOfCharacters(const std::filesystem::path& Player);
	CARROTUSCORE_API std::filesystem::path FolderOfCharacters(const std::filesystem::path& Player, const std::string& Mod);
}
