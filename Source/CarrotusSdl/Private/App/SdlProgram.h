#pragma once

#include "App/SystemWebPages.h"
#include "Shell/GameProgram.h"
#include "Shell/UpdateCheck.h"

#include <filesystem>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace SdlKit
{
	class FSoundOutput;
	class FWindow;
}

namespace Carrotus::Sdl
{
	class FControllers;

	/** The program as the games know it: its window, its sound, the player's controllers and settings. */
	class FSdlProgram final : public IGameProgram
	{
	public:
		/** Their settings are read from the file, which is written when there is none. */
		explicit FSdlProgram(std::filesystem::path InFile);
		virtual ~FSdlProgram() override;

		/** What the games' questions are asked of, once it is there. The window stands as the settings have it from now on. Both outlast it. */
		void Take(SdlKit::FWindow& InWindow, const FControllers& InControllers);
		/** What plays the games' sound from now on, silent until SetHeld lets it go; the games are played without it all the same. */
		void OpenSound();
		SdlKit::FSoundOutput* Sound() { return Output.get(); }
		/** The games' titles tell the port's version from now on. GitHub is asked for a newer one if somebody attends and has not declined that. */
		void TellVersion(bool bAttended);
		/** The player wants to bring in more of their games; asked once. */
		bool TakeAddGames() { return std::exchange(bAddsGames, false); }
		/** Fills the window's display, or leaves it again. */
		void ToggleFullScreen();

		virtual void Tell(ETold What, const std::string& Line) override;
		virtual const FPlayerSettings& Settings() const override { return Chosen; }
		virtual void ChangeSettings(const FPlayerSettings& Settings) override;
		virtual std::vector<FDisplaySize> WindowSizes() const override;
		virtual FDisplaySize WindowSize() const override;
		virtual bool CanShowFiles() const override;
		virtual void ShowFile(const std::filesystem::path& Path) override;
		virtual bool HasController(int32 Number) const override;
		virtual EControllerKind KindOfController(int32 Number) const override;
		virtual bool IsCapsLockOn() const override;
		virtual FDay Today() const override;
		virtual bool IsTouched() const override;
		virtual bool CanAddGames() const override;
		virtual void AddGames() override { bAddsGames = true; }
		virtual FUpdateCheck* Updates() override { return Version ? &*Version : nullptr; }
		virtual void Hear(IGameShell* Shell) override;

	private:
		void Save();
		void StandWindow();

		const std::filesystem::path File;
		FPlayerSettings Chosen;
		bool bAddsGames = false;
		SdlKit::FWindow* Window = nullptr;
		const FControllers* Controllers = nullptr;
		FSystemWebPages Web;
		std::optional<FUpdateCheck> Version;

		/** The game that is heard, which the sound's own thread asks. */
		std::mutex Hearing;
		IGameShell* Heard = nullptr;
		std::unique_ptr<SdlKit::FSoundOutput> Output;
	};
}
