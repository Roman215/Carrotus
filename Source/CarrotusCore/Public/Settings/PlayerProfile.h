#pragma once

#include <filesystem>
#include <functional>
#include <string>

namespace Carrotus
{
	/** The folders a player's files are in. */
	struct FPlayerProfile
	{
		std::filesystem::path Settings;
		std::filesystem::path Saves;
		/** In the program's own folder, where the engine's files then belong too. */
		bool bIsPortable = false;

		CARROTUSCORE_API std::filesystem::path SettingsFile() const;
	};

	/** Takes a line for the log, and whether it tells of a fault. */
	using FProfileReport = std::function<void(bool bIsFault, const std::string& Line)>;

	/**
	 * A desktop user's profile, in the folder Romasters' ports share where the system keeps programs' data. One made before they
	 * shared it is beside that folder until MovedUserProfile. Base is Windows' folder of local application data, and the user's
	 * home folder elsewhere (Linux keeps to XDG's variables where they are set).
	 */
	CARROTUSCORE_API FPlayerProfile UserProfile(const std::filesystem::path& Base);

	/** UserProfile's, moved into the shared folder first where it is still beside it. Where it cannot move, reported, it is used as it is. */
	CARROTUSCORE_API FPlayerProfile MovedUserProfile(const std::filesystem::path& Base, const FProfileReport& Report);

	/**
	 * The profile of a program in the folder Program: the folder Portable in it where the player has made one, with the user's
	 * profile copied there first (PortableProfile.h), else MovedUserProfile's. Where the copy fails, reported, the user's is used
	 * where it lies.
	 */
	CARROTUSCORE_API FPlayerProfile ProfileOfProgram(const std::filesystem::path& Program, const std::filesystem::path& Base, const FProfileReport& Report);
}
