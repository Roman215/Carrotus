#pragma once

#include "App/PlayedPace.h"
#include "App/ProgramFiles.h"
#include "App/ProgramLog.h"
#include "App/SdlProgram.h"
#include "Input/DeviceInput.h"
#include "Kit/Dialogs.h"
#include "Kit/FolderCopy.h"
#include "Kit/Gpu/WindowGpu.h"
#include "Kit/Window.h"
#include "Rendering/FrameRenderer.h"
#include "Rendering/TouchPadRenderer.h"
#include "Shell/GameRun.h"
#include "Shell/PlayersGames.h"

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>

#include <memory>
#include <optional>
#include <string>

namespace Carrotus::Sdl
{
	/** The games in a window, played with the player's own files and devices and shown as often as the display does; while none of theirs is found
	 * they are asked for one. */
	class FSdlApp final
	{
	public:
		/** Null when the window or the GPU cannot be had, which the player is told. */
		static std::unique_ptr<FSdlApp> Start(int ArgumentCount, const char* const* Arguments);
		~FSdlApp();

		SDL_AppResult Iterate();
		SDL_AppResult HandleEvent(const SDL_Event& Event);

	private:
		explicit FSdlApp(FProgramFiles InFiles);

		/** The window and what draws in it; false when they cannot be had. */
		bool OpenWindow();
		/** Told that the run before has crashed, where the system told nothing of it then. */
		void TellOfCrash();

		/** The games are looked for and one is begun; false without any, or with one that cannot be played. */
		bool Begin();
		/** No game runs: a copy is looked for, and the player told where it goes. */
		SDL_AppResult AwaitGames();
		SDL_AppResult AskForGames();
		SDL_AppResult TellOfProblem();
		void TakeFolder(const std::string& Folder);
		/** Where the player's games have to be copied to the program, they are. */
		void BeginCopy();
		/** What has come of it, once it is done; the games that are there now are known afterwards. */
		void FollowCopy();

		/** The game keeps up with the clock, unless it is held. */
		SDL_AppResult Play(bool bHeld);
		void FollowPointer();
		/** False when the GPU takes no more. */
		bool Draw();

		const FProgramFiles Files;
		FProgramLog Log;
		FSdlProgram Program;
		FPlayersGames Games;
		FGameRun Run;
		FDeviceInput Input;
		std::unique_ptr<SdlKit::FWindow> Window;
		std::unique_ptr<SdlKit::FWindowGpu> Gpu;
		std::unique_ptr<FFrameRenderer> Renderer;
		std::unique_ptr<FTouchPadRenderer> TouchRenderer;
		SdlKit::FFileDialog Dialog;
		SdlKit::FFolderCopy Copy;

		/** The player is to be asked for their games, which they are where they can answer. */
		bool bAsks = true;
		/** Told above the question: what has come of the folder they chose. */
		std::string Answer;
		/** When the games were last looked for, by SDL's clock. */
		Uint64 Looked = 0;
		bool bShowsPointer = true;

		/** The seconds left to play while nobody attends (none: the player leaves), and how evenly it went. */
		std::optional<double> Unattended;
		FPlayedPace Pace;
		Uint64 LastFrame = 0;
		/** How long the display kept the last frame waiting. */
		Uint64 Waited = 0;
	};
}
