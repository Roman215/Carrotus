#include "OwnFolders.h"

#include <map>
#include <system_error>

namespace Carrotus::Mods
{
	std::filesystem::path FindIn(const std::filesystem::path& Folder, std::string_view Name)
	{
		std::filesystem::path AsNamed = Folder / PathOf(Name);
		std::error_code Error;
		if (std::filesystem::exists(AsNamed, Error))
		{
			return AsNamed;
		}
		const std::size_t Slash = Name.find('/');
		const std::string Small = InSmall(Name.substr(0, Slash));
		for (std::filesystem::directory_iterator It(Folder, Error), End; !Error && It != End; It.increment(Error))
		{
			if (InSmall(TextOf(It->path().filename())) == Small)
			{
				return Slash == std::string_view::npos ? It->path() : FindIn(It->path(), Name.substr(Slash + 1));
			}
		}
		return AsNamed;
	}

	std::vector<std::filesystem::path> FindFolders(const FOwnKind& Kind, const std::filesystem::path& Player, const FModOptions& Options)
	{
		if (Player.empty())
		{
			return {};
		}
		std::vector<std::filesystem::path> Places;
		for (const std::string& Mod : NamesOfMods(Player))
		{
			if (Options.IsOn(Mod))
			{
				Places.push_back(FolderOf(Kind, Player, Mod));
			}
		}
		if (Options.bOwnFiles)
		{
			Places.push_back(FolderOf(Kind, Player));
		}
		std::map<std::string, std::filesystem::path> Found;
		for (const std::filesystem::path& Place : Places)
		{
			std::error_code Error;
			for (std::filesystem::directory_iterator It(Place, Error), End; !Error && It != End; It.increment(Error))
			{
				std::error_code Unreadable;
				if (std::filesystem::is_regular_file(FindIn(It->path(), Kind.File), Unreadable))
				{
					Found.insert_or_assign(InSmall(TextOf(It->path().filename())), It->path());
				}
			}
		}
		std::vector<std::filesystem::path> Folders;
		for (auto& [Name, Folder] : Found)
		{
			Folders.push_back(std::move(Folder));
		}
		return Folders;
	}
}
