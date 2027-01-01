#include "Settings/PlayerProfile.h"

#include "Foundation/FolderMoves.h"
#include "Foundation/PathText.h"
#include "Settings/PortableProfile.h"

#include <array>
#include <cstdlib>
#include <system_error>

namespace Carrotus
{
	namespace
	{
		constexpr const char* SharedName = "Romasters";
		constexpr const char* ProgramName = "Carrotus";
		constexpr const char* SavesName = "Saves";
		constexpr const char* PortableName = "Portable";

#if !defined(_WIN32) && !defined(__APPLE__)
		/** An XDG base directory: its variable, or its default. */
		std::filesystem::path XdgFolder(const char* Variable, const std::filesystem::path& Default)
		{
			const char* const Folder = std::getenv(Variable);
			return Folder != nullptr && *Folder != '\0' ? std::filesystem::path(Folder) : Default;
		}
#endif

		/** The profile in the folder Name of the folders the system keeps programs' data in. */
		FPlayerProfile ProfileIn(const std::filesystem::path& Base, const std::filesystem::path& Name)
		{
#if defined(_WIN32)
			const std::filesystem::path Folder = Base / Name;
			return {Folder, Folder / SavesName};
#elif defined(__APPLE__)
			const std::filesystem::path Folder = Base / "Library" / "Application Support" / Name;
			return {Folder, Folder / SavesName};
#else
			return {XdgFolder("XDG_CONFIG_HOME", Base / ".config") / Name, XdgFolder("XDG_DATA_HOME", Base / ".local" / "share") / Name / SavesName};
#endif
		}

		FPlayerProfile SharedProfile(const std::filesystem::path& Base)
		{
			return ProfileIn(Base, std::filesystem::path(SharedName) / ProgramName);
		}
	}

	std::filesystem::path FPlayerProfile::SettingsFile() const
	{
		return Settings / "Settings.txt";
	}

	FPlayerProfile UserProfile(const std::filesystem::path& Base)
	{
		const FPlayerProfile Shared = SharedProfile(Base);
		const FPlayerProfile Before = ProfileIn(Base, ProgramName);
		std::error_code Error;
		// Every start writes the settings' file. Without one, the shared folder holds at most the engine's own files.
		const bool bUsed = std::filesystem::exists(Shared.SettingsFile(), Error);
		const bool bBefore = std::filesystem::is_directory(Before.Settings, Error) || std::filesystem::is_directory(Before.Saves.parent_path(), Error);
		return !bUsed && bBefore ? Before : Shared;
	}

	FPlayerProfile MovedUserProfile(const std::filesystem::path& Base, const FProfileReport& Report)
	{
		const FPlayerProfile User = UserProfile(Base);
		const FPlayerProfile Shared = SharedProfile(Base);
		if (User.Settings == Shared.Settings)
		{
			return Shared;
		}
		// On Linux the settings and the saves are in two folders.
		const std::array<FFolderMove, 2> Moves{{{User.Settings, Shared.Settings}, {User.Saves.parent_path(), Shared.Saves.parent_path()}}};
		const std::optional<FError> Failed = MoveFolders(Moves);
		if (Report)
		{
			Report(Failed.has_value(),
				Failed ? "The settings and saves stay where they are for this run: " + Failed->Message
					   : "The settings and saves moved from " + PathText(User.Settings) + " to " + PathText(Shared.Settings));
		}
		return Failed ? User : Shared;
	}

	FPlayerProfile ProfileOfProgram(const std::filesystem::path& Program, const std::filesystem::path& Base, const FProfileReport& Report)
	{
		const std::filesystem::path Folder = Program / PortableName;
		std::error_code Error;
		if (!std::filesystem::is_directory(Folder, Error))
		{
			return MovedUserProfile(Base, Report);
		}
		const FPlayerProfile User = UserProfile(Base);
		const FPlayerProfile Portable{Folder, Folder / SavesName, true};
		const TResult<bool> Copied = CopyIntoPortable(User, Portable);
		if (Report && !Copied)
		{
			Report(true, "The folder " + PathText(Folder) + " is not used for this run: " + Copied.Error().Message);
		}
		else if (Report && *Copied)
		{
			Report(false, "The settings and saves in " + PathText(User.Settings) + " were copied to " + PathText(Folder));
		}
		return Copied ? Portable : User;
	}
}
