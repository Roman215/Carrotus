#pragma once

#include "Settings/PlayerProfile.h"
#include "Support/ScratchFolder.h"

#include <array>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>

namespace Carrotus::Tests
{
	/** While one is there, Path is the base of a user's folders, whatever this system's own user has set. */
	class FUserBase
	{
	public:
		explicit FUserBase(const FScratchFolder& Scratch) : Path(Scratch.Path / "Base")
		{
#if !defined(_WIN32) && !defined(__APPLE__)
			for (std::size_t Index = 0; Index < Variables.size(); ++Index)
			{
				if (const char* const Set = std::getenv(Variables[Index]))
				{
					Before[Index] = Set;
				}
				unsetenv(Variables[Index]);
			}
#endif
		}
		~FUserBase()
		{
#if !defined(_WIN32) && !defined(__APPLE__)
			for (std::size_t Index = 0; Index < Variables.size(); ++Index)
			{
				if (Before[Index])
				{
					setenv(Variables[Index], Before[Index]->c_str(), 1);
				}
			}
#endif
		}
		FUserBase(const FUserBase&) = delete;
		FUserBase& operator=(const FUserBase&) = delete;

		const std::filesystem::path Path;

	private:
		static constexpr std::array<const char*, 2> Variables{"XDG_CONFIG_HOME", "XDG_DATA_HOME"};
		std::array<std::optional<std::string>, 2> Before;
	};

	/** Where the first versions kept the profile of the user at Base. */
	inline FPlayerProfile BeforeIn(const std::filesystem::path& Base)
	{
#if defined(_WIN32)
		return {Base / "Carrotus", Base / "Carrotus" / "Saves"};
#elif defined(__APPLE__)
		const std::filesystem::path Folder = Base / "Library" / "Application Support" / "Carrotus";
		return {Folder, Folder / "Saves"};
#else
		return {Base / ".config" / "Carrotus", Base / ".local" / "share" / "Carrotus" / "Saves"};
#endif
	}

	/** Such a profile with a setting, two logs and a save. */
	inline FPlayerProfile PutBefore(const FScratchFolder& Scratch, const std::filesystem::path& Base)
	{
		FPlayerProfile Before = BeforeIn(Base);
		Scratch.Write(Before.SettingsFile(), "settings");
		Scratch.Write(Before.Settings / "Saved" / "Logs" / "Carrotus.log", "old log");
		Scratch.Write(Before.Settings / "Saved" / "Logs" / "Older.log", "older log");
		Scratch.Write(Before.Saves / "jazz1" / "SAVE.0", "first");
		return Before;
	}
}
