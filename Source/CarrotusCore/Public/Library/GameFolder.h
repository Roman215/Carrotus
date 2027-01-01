#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	namespace Mods
	{
		class FModFiles;
	}

	/**
	 * The files of one folder by their names in any case, as DOS and Windows find them whatever the system's own rules are.
	 * Only ever read. A mod's whole files stand in for those of the same name.
	 */
	class FGameFolder
	{
	public:
		FGameFolder() = default;
		CARROTUSCORE_API explicit FGameFolder(const std::filesystem::path& InPath, std::shared_ptr<const Mods::FModFiles> InMods = nullptr);

		const std::filesystem::path& Path() const { return Folder; }

		CARROTUSCORE_API bool Has(std::string_view Name) const;
		/** Where a file lies, by its real name; nothing for one the folder lacks. */
		CARROTUSCORE_API std::filesystem::path Find(std::string_view Name) const;
		/** A file's bytes; an error when it is missing or unreadable. */
		CARROTUSCORE_API TResult<std::vector<uint8>> Read(std::string_view Name) const;
		/** The files whose names end with Ending ("" for all), in lower case and in order. */
		CARROTUSCORE_API std::vector<std::string> Names(std::string_view Ending = {}) const;

		/** What stands in for the game's own; nothing where no mod is on. */
		const Mods::FModFiles* Mods() const { return InPlace.get(); }
		/** The same files, but none of what they hold replaced. */
		FGameFolder WithoutMods() const
		{
			FGameFolder Own = *this;
			Own.InPlace = nullptr;
			return Own;
		}

	private:
		std::filesystem::path Folder;
		std::map<std::string, std::filesystem::path, std::less<>> Files;
		std::shared_ptr<const Mods::FModFiles> InPlace;
	};
}
