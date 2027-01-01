#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Mods
{
	struct FGamePicture;
	struct FGamePalette;

	/** The folders of a game's files that stand in for its own. */
	namespace Folder
	{
		inline constexpr std::string_view Pictures = "pictures";
		inline constexpr std::string_view Palettes = "palettes";
		inline constexpr std::string_view Sounds = "sounds";
		inline constexpr std::string_view Music = "music";
		inline constexpr std::string_view Words = "words";
		/** Whole files as the game has them, under their own names. */
		inline constexpr std::string_view Files = "files";
	}

	/** What stands in for a game's own content: the files of the mods that are on, then the player's. */
	class FModFiles
	{
	public:
		struct FFile
		{
			std::filesystem::path Path;
			/** In small letters, with its dot. */
			std::string Ending;
			/** It holds only what is otherwise than in the game. */
			bool bOnlyChanges = false;
		};

		/** All of some folders, each one game's within a mod, in the order they are laid over each other; nothing where they hold no file. */
		CARROTUSCORE_API static std::shared_ptr<const FModFiles> Gather(std::span<const std::filesystem::path> Folders);

		/** Whether a folder holds any, "pictures/sprites" for one. */
		CARROTUSCORE_API bool HasUnder(std::string_view Folder) const;
		/** Those for a name, "pictures/sprites/000/017", without an ending but in `files`; the one that counts most last. */
		CARROTUSCORE_API std::span<const FFile> For(std::string_view Name) const;
		/** The names of all in a folder, as For takes them, in order. */
		CARROTUSCORE_API std::vector<std::string> NamesUnder(std::string_view Folder) const;

		/** A file's bytes; none where it cannot be read, which is noted. */
		CARROTUSCORE_API std::vector<uint8> Read(const FFile& File) const;
		/** Tries the files for a name, the one that counts most first, until Take gives no reason against one; others are noted. Whether one was taken. */
		CARROTUSCORE_API bool TakeOne(std::string_view Name, const std::function<std::optional<FError>(const FFile&, std::span<const uint8>)>& Take) const;
		/** Notes a file that cannot be used, for the player to read. */
		CARROTUSCORE_API void Note(const FFile& File, std::string_view Why) const;
		CARROTUSCORE_API std::vector<std::string> Notes() const;
		CARROTUSCORE_API int32 NoteCount() const;

		/** The picture with the files there are for it laid over it; nothing where none could be, and where they show it as it is. */
		CARROTUSCORE_API std::optional<FGamePicture> Laid(const FGamePicture& Picture) const;
		/** The same for each of some, several at once. */
		CARROTUSCORE_API std::vector<std::optional<FGamePicture>> Laid(std::span<const FGamePicture> Pictures) const;
		/** Lays the files there are for pictures and palettes over them. */
		CARROTUSCORE_API void PutOver(std::vector<FGamePicture> Pictures) const;
		CARROTUSCORE_API void PutOver(std::span<const FGamePalette> Palettes) const;

		/** A path as all are looked up: small letters, `/`, of a part that begins with a number the number alone, "017-turtle" as "17". */
		CARROTUSCORE_API static std::string Key(std::string_view Name);

	private:
		void Add(const std::filesystem::path& Root);

		std::map<std::string, std::vector<FFile>, std::less<>> Files;
		mutable std::mutex NotesLock;
		mutable std::vector<std::string> NotesTaken;
	};
}
