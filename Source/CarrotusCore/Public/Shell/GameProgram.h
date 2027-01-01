#pragma once

#include "Input/ControllerKinds.h"
#include "Settings/PlayerSettings.h"
#include "Shell/ShellHost.h"

#include <filesystem>
#include <string>
#include <vector>

namespace Carrotus
{
	class FUpdateCheck;
	class IGameShell;

	/** How bad it is what a line of the log tells. */
	enum class ETold : uint8
	{
		Note,
		Warning,
		Trouble,
	};

	/** The program around the games: its window, the player's devices and settings, its log. There is one for each way the port is built. */
	class IGameProgram
	{
	public:
		virtual ~IGameProgram() = default;

		/** A line for its log. */
		virtual void Tell(ETold What, const std::string& Line) = 0;

		virtual const FPlayerSettings& Settings() const = 0;
		/** They are kept, and all that follows them does so at once. */
		virtual void ChangeSettings(const FPlayerSettings& Settings) = 0;

		/** As IShellHost has them. */
		virtual std::vector<FDisplaySize> WindowSizes() const = 0;
		virtual FDisplaySize WindowSize() const = 0;
		virtual bool CanShowFiles() const = 0;
		virtual void ShowFile(const std::filesystem::path& Path) = 0;
		virtual bool HasController(int32 Number) const = 0;
		virtual EControllerKind KindOfController(int32 Number) const = 0;
		virtual bool IsCapsLockOn() const = 0;
		virtual FDay Today() const = 0;
		virtual bool IsTouched() const { return false; }
		virtual bool CanAddGames() const { return false; }
		virtual void AddGames() {}
		virtual FUpdateCheck* Updates() { return nullptr; }

		/** The game that is heard from now on; none for silence. Once this returns, the one before is asked for no more sound. */
		virtual void Hear(IGameShell* Shell) = 0;
	};
}
