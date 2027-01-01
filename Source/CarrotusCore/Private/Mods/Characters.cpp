#include "Mods/Characters.h"

#include "Foundation/WholeFiles.h"
#include "Mods/ModFiles.h"
#include "Mods/WordFile.h"
#include "OwnFolders.h"

#include <algorithm>
#include <array>
#include <optional>

namespace Carrotus::Mods
{
	namespace
	{
		constexpr FOwnKind Characters{"Characters", "characters", CharacterFile};
		constexpr std::string_view NameLine = "name";
		constexpr std::string_view BaseLine = "plays like";
		constexpr std::array<std::string_view, 4> Bases{"jazz", "spaz", "lori", "jazz 1"};

		/** Nothing where its file cannot be read. */
		std::optional<FCharacter> ReadCharacter(const std::filesystem::path& Folder)
		{
			const TResult<std::optional<std::vector<uint8>>> File = ReadWholeFile(FindIn(Folder, CharacterFile));
			if (!File || !File.Value())
			{
				return std::nullopt;
			}
			FCharacter Character;
			Character.Folder = Folder;
			Character.Key = TextOf(Folder.filename());
			Character.Name = Character.Key;
			std::string Base;
			ReadWords(*File.Value(), std::array{FNamedWord{std::string(NameLine), &Character.Name}, FNamedWord{std::string(BaseLine), &Base}});
			const auto Found = std::ranges::find(Bases, std::string_view(Base));
			Character.Base = Found != Bases.end() ? static_cast<EPlaysLike>(Found - Bases.begin()) : EPlaysLike::Jazz;
			Character.Files = FModFiles::Gather(std::array{Folder});
			return Character;
		}
	}

	std::filesystem::path FolderOfCharacters(const std::filesystem::path& Player) { return FolderOf(Characters, Player); }

	std::filesystem::path FolderOfCharacters(const std::filesystem::path& Player, const std::string& Mod) { return FolderOf(Characters, Player, Mod); }

	FCast FCast::Find(const std::filesystem::path& Player, const FModOptions& Options)
	{
		FCast Cast;
		for (const std::filesystem::path& Folder : FindFolders(Characters, Player, Options))
		{
			if (std::optional<FCharacter> Character = ReadCharacter(Folder))
			{
				Cast.All.push_back(std::move(*Character));
			}
		}
		return Cast;
	}

	int32 FCast::NumberOf(std::string_view Key) const
	{
		const auto Found = std::ranges::find(All, InSmall(Key), [](const FCharacter& Each) { return InSmall(Each.Key); });
		return Key.empty() || Found == All.end() ? 0 : static_cast<int32>(Found - All.begin()) + 1;
	}

	void FCast::LeaveOut(EPlaysLike Base) { std::erase_if(All, [Base](const FCharacter& Each) { return Each.Base == Base; }); }

	std::vector<uint8> WriteCharacter(std::string_view Name, EPlaysLike Base)
	{
		constexpr std::string_view Heading = "# A character of your own: who it is, and whose way it plays (jazz, spaz, lori or jazz 1).\n"
											 "# What it has no picture or sound of here is that rabbit's.\n";
		std::string Called(Name);
		std::string Like(Bases[static_cast<std::size_t>(Base)]);
		return WriteWords(Heading, std::array{FNamedWord{std::string(NameLine), &Called}, FNamedWord{std::string(BaseLine), &Like}});
	}
}
