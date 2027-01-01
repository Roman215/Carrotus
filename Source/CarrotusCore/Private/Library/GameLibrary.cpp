#include "Library/GameLibrary.h"

#include "Foundation/Sha1.h"
#include "Library/GameFolder.h"
#include "Library/GogInstalls.h"

#include <algorithm>
#include <optional>
#include <system_error>

namespace Carrotus
{
	namespace
	{
		/** The game a folder's files are of, by one only that game has; none for any other folder. */
		std::optional<EGame> GameIn(const FGameFolder& Folder)
		{
			if (Folder.Has("anims.j2a"))
			{
				return EGame::Jazz2;
			}
			return Folder.Has("mainchar.000") ? std::optional<EGame>(EGame::Jazz1) : std::nullopt;
		}

		struct FFoundProgram
		{
			const FEdition* Edition = nullptr;
			std::filesystem::path Path;
		};

		/** The first program of a known release of the game among the folder's. */
		std::optional<FFoundProgram> FindProgram(const FGameFolder& Folder, EGame Game)
		{
			for (const std::string& Name : Folder.Names(".exe"))
			{
				const std::filesystem::path Path = Folder.Find(Name);
				std::error_code Error;
				const std::uintmax_t Size = std::filesystem::file_size(Path, Error);
				const std::span<const FEdition> Known = KnownEditions();
				if (Error || std::none_of(Known.begin(), Known.end(), [&](const FEdition& Edition) { return Edition.Game == Game && Edition.ProgramSize == Size; }))
				{
					continue;
				}
				const TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
				if (!Bytes)
				{
					continue;
				}
				const std::string Hash = FSha1::ToHex(FSha1::Hash(*Bytes));
				const auto Edition = std::find_if(Known.begin(), Known.end(), [&](const FEdition& Each) { return Each.ProgramSha1 == Hash; });
				if (Edition != Known.end())
				{
					return FFoundProgram{&*Edition, Path};
				}
			}
			return std::nullopt;
		}

		std::vector<std::string> MissingFrom(const FGameFolder& Folder, const FEdition& Edition)
		{
			std::vector<std::string> Missing;
			for (const std::string_view File : Edition.Files)
			{
				if (!Folder.Has(File))
				{
					Missing.emplace_back(File);
				}
			}
			return Missing;
		}

		void LookIn(const std::filesystem::path& Path, FGameLibrary& Library)
		{
			const FGameFolder Folder(Path);
			const std::optional<EGame> Game = GameIn(Folder);
			if (!Game)
			{
				return;
			}
			const std::optional<FFoundProgram> Program = FindProgram(Folder, *Game);
			std::vector<std::string> Missing = Program ? MissingFrom(Folder, *Program->Edition) : std::vector<std::string>{};
			if (!Program || !Missing.empty())
			{
				Library.Unusable.push_back({Path, *Game, std::move(Missing)});
			}
			else if (Library.Find(Program->Edition->Id) == nullptr)
			{
				Library.Editions.push_back({Program->Edition->Id, Program->Path});
			}
		}

		/** A folder and those below it, parents first and in their names' order, so the same copy is found every time. */
		std::vector<std::filesystem::path> FoldersFrom(const std::filesystem::path& Root, int32 Depth)
		{
			std::vector<std::filesystem::path> Folders{Root};
			std::error_code Error;
			for (std::filesystem::recursive_directory_iterator It(Root, std::filesystem::directory_options::skip_permission_denied, Error), End;
				 !Error && It != End; It.increment(Error))
			{
				std::error_code Unreadable;
				if (It.depth() + 1 >= Depth)
				{
					It.disable_recursion_pending();
				}
				if (It->is_directory(Unreadable))
				{
					Folders.push_back(It->path());
				}
			}
			std::sort(Folders.begin(), Folders.end());
			return Folders;
		}
	}

	const FInstalledEdition* FGameLibrary::Find(EEdition Edition) const
	{
		const auto Found = std::find_if(Editions.begin(), Editions.end(), [Edition](const FInstalledEdition& Each) { return Each.Edition == Edition; });
		return Found == Editions.end() ? nullptr : &*Found;
	}

	FGameLibrary FindGames(std::span<const std::filesystem::path> Folders, int32 Depth)
	{
		FGameLibrary Library;
		std::vector<std::filesystem::path> Seen;
		for (const std::filesystem::path& Root : Folders)
		{
			for (const std::filesystem::path& Folder : FoldersFrom(Root, Depth))
			{
				if (Library.HasEverything())
				{
					break;
				}
				if (std::find(Seen.begin(), Seen.end(), Folder) == Seen.end())
				{
					Seen.push_back(Folder);
					LookIn(Folder, Library);
				}
			}
		}
		std::sort(Library.Editions.begin(), Library.Editions.end(),
			[](const FInstalledEdition& A, const FInstalledEdition& B) { return A.Edition < B.Edition; });
		return Library;
	}

	FGameLibrary FindGames(const std::filesystem::path& GamesFolder, std::span<const std::filesystem::path> PlayerFolders)
	{
		std::vector<std::filesystem::path> Folders{GamesFolder};
		Folders.insert(Folders.end(), PlayerFolders.begin(), PlayerFolders.end());
		const std::vector<std::filesystem::path> Gog = GogInstallFolders();
		Folders.insert(Folders.end(), Gog.begin(), Gog.end());
		return FindGames(Folders);
	}
}
