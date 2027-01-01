#pragma once

#include "Library/GameLibrary.h"
#include "Shell/GameEntry.h"
#include "Settings/PlayerSettings.h"

#include <filesystem>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace Carrotus
{
	class FUpdateCheck;

	struct FDay
	{
		int32 Month = 1;
		int32 Day = 1;
	};

	/** What a game asks of the platform it runs on: the player's settings, the window, a place for its files, the other games. */
	class IShellHost
	{
	public:
		virtual ~IShellHost() = default;

		virtual const FPlayerSettings& Settings() const = 0;
		/** The player changed the settings: they are kept, and all that follows them does so at once. */
		virtual void ChangeSettings(const FPlayerSettings& Settings) = 0;

		/** The sizes a window can take, smallest first; none where the game has no window of its own. */
		virtual std::vector<FDisplaySize> WindowSizes() const = 0;
		virtual FDisplaySize WindowSize() const = 0;

		/** A file of this game's among the player's saves; nothing where there is none. */
		virtual std::optional<std::vector<uint8>> Kept(std::string_view File) const = 0;
		/** The same of another edition's. */
		virtual std::optional<std::vector<uint8>> KeptBy(EEdition Edition, std::string_view File) const = 0;
		/** The names of all files there, of this game's or of another edition's. */
		virtual std::vector<std::string> NamesKept() const = 0;
		virtual std::vector<std::string> NamesKeptBy(EEdition Edition) const = 0;
		/** Keeps a file there, whole in place of the one before; false where it cannot be written. */
		virtual bool Keep(std::string_view File, std::span<const uint8> Bytes) = 0;

		/** Where the player has mods and files of their own, and where others are put out for them; empty where there is no such place. */
		virtual std::filesystem::path PlayersFolder() const = 0;
		/** Whether the player can be shown a folder or a text beside the game. */
		virtual bool CanShowFiles() const = 0;
		virtual void ShowFile(const std::filesystem::path& Path) = 0;

		/** Whether there is a controller of a number, from 0 to ControllerCount - 1. */
		virtual bool HasController(int32 Number) const = 0;
		/** Whose buttons one that is there has. */
		virtual EControllerKind KindOfController(int32 Number) const = 0;
		virtual bool IsCapsLockOn() const = 0;

		virtual FDay Today() const = 0;
		/** The game fills a screen that is played on with the fingers: there is no window, and controls are drawn over the game. */
		virtual bool IsTouched() const { return false; }
		/** The player can bring in more of their games where they could not put them beside the port themselves. */
		virtual bool CanAddGames() const { return false; }
		virtual void AddGames() {}
		/** The version of the port, which its titles show; none where nobody is told of it. */
		virtual FUpdateCheck* Updates() { return nullptr; }
		/** Another number whenever a game is started, for its dice. */
		virtual uint32 Seed() const = 0;

		/** The other editions the player has that the port plays. */
		virtual std::vector<EEdition> OtherGames() const = 0;
		/** Where the player has an edition; nothing for one they do not have. */
		virtual std::optional<FInstalledEdition> Installed(EEdition Edition) const = 0;
		/** The other game while somebody from there visits this one; nothing at home. */
		virtual std::optional<EGame> ComesFrom() const { return std::nullopt; }
		/** Goes over to another edition after this step. */
		virtual void GoTo(const FGameEntry& Entry) = 0;
	};
}
