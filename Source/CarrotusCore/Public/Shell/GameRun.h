#pragma once

#include "Input/HeldKeys.h"
#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Presentation/FrameShown.h"
#include "Shell/GameEntry.h"
#include "Shell/GameShell.h"
#include "Timing/StepClock.h"

#include <chrono>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace Carrotus
{
	class FPlayersGames;
	class FRunHost;
	class IGameProgram;

	/** How a run begins that is not a player's own. */
	struct FGameStart
	{
		/** Which game, whatever was played last; none for that one. */
		std::optional<EEdition> Edition;
		/** Right in a level, without the menus: the one of the two that belongs to the game. */
		std::optional<Jazz1::FStartAt> Jazz1Level;
		std::optional<Jazz2::FStartAt> Jazz2Level;
		/** How the player comes into it from another one. */
		std::optional<FGameEntry> From;

		/** The same in one edition. A level of a game stays in its own where that is one of the other game; what a player has made is in any. */
		CARROTUSCORE_API void PlayIn(EEdition Other);
	};

	/**
	 * For trying things out: "world,level[,difficulty[,character]]" of the first game or "file[,difficulty[,character]]" of the second, the characters
	 * being Jazz, Spaz and Lori, and in the first game the second's Jazz; "*episode[/level][,difficulty[,character]]" for one that a player has made; or
	 * "editor". More characters of the first game play together. Nothing for a text that is none of these.
	 */
	CARROTUSCORE_API std::optional<FGameStart> StartInLevel(std::string_view Written);

	/** The game that is played: its steps by the clock, the player's keys, and what is seen of it. */
	class FGameRun
	{
	public:
		/** The program and its games outlast it. The games keep their files below the first folder; mods and what the player made lie in the second. */
		CARROTUSCORE_API FGameRun(IGameProgram& InProgram, FPlayersGames& InGames, std::filesystem::path InSavesFolder, std::filesystem::path InModsFolder);
		CARROTUSCORE_API ~FGameRun();
		FGameRun(const FGameRun&) = delete;
		FGameRun& operator=(const FGameRun&) = delete;

		/** Begins the game played last, or the first that was found; false when it cannot be played, for the reason Problem tells. */
		CARROTUSCORE_API bool Begin(const FGameStart& Start = {});
		CARROTUSCORE_API void End();
		bool IsRunning() const { return Shell != nullptr; }
		/** Why no game runs. */
		const std::string& Problem() const { return Trouble; }
		IGameShell* Playing() const { return Shell.get(); }
		FHeldKeys& PressedKeys() { return Keys; }

		/** What came of some time. */
		enum class EOutcome : uint8
		{
			GoesOn,
			/** It has ended, and Problem says why. */
			Failed,
			/** The player has left it, and it has ended. */
			Over,
		};
		/** So much time passes for the game. */
		CARROTUSCORE_API EOutcome Advance(double Seconds);
		/** As much as has passed since this was last called; none while the game is held. */
		CARROTUSCORE_API EOutcome KeepUp(bool bHeld);

		/** The game as it is now, for a window that is so large. It holds until the game goes on. */
		CARROTUSCORE_API FFrameShown Show(FDisplaySize InArea);

	private:
		std::optional<EEdition> Choose() const;
		bool Begin(EEdition Edition, const FGameStart& Start);
		bool Refuse(std::string Why);

		IGameProgram& Program;
		FPlayersGames& Games;
		const std::filesystem::path SavesFolder;
		const std::filesystem::path ModsFolder;
		/** Outlives the game, which asks it. */
		std::unique_ptr<FRunHost> Host;
		std::unique_ptr<IGameShell> Shell;
		FHeldKeys Keys;
		FStepClock Clock;
		/** What the window had room for when it was last drawn: a game that comes after another begins with it. */
		FDisplaySize Area;
		std::chrono::steady_clock::time_point KeptUp;
		std::string Trouble;
		/** Each game counts its sheets for itself: the number of the one shown last, and how many there have been over all games. */
		std::optional<uint32> SheetOfGame;
		uint32 SheetsShown = 0;
	};
}
