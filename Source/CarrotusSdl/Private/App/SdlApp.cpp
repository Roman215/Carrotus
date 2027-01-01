#include "App/SdlApp.h"

#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"
#include "Kit/CrashReport.h"
#include "Kit/SoundOutput.h"

#include <SDL3/SDL_hints.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_mouse.h>
#include <SDL3/SDL_timer.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <string_view>
#include <utility>
#include <vector>

#if defined(SDL_PLATFORM_LINUX)
#include "WindowIcon.h"
#endif

namespace Carrotus::Sdl
{
	namespace
	{
		constexpr const char* Title = "Carrotus";

		/** How often the games are looked for again where nobody is there to say when. */
		constexpr Uint64 LookAgain = SDL_SECONDS_TO_NS(2);
		/** What a game that stands still behind another window waits between its frames. */
		constexpr Uint32 StandingMilliseconds = 10;

		double SecondsOf(Uint64 Nanoseconds) { return static_cast<double>(Nanoseconds) / static_cast<double>(SDL_NS_PER_SECOND); }

		/** How long the program plays when nobody attends it, for a check of it (-Seconds=n; none: until it is left). */
		std::optional<double> SecondsGiven(int ArgumentCount, const char* const* Arguments)
		{
			constexpr std::string_view Name = "-Seconds=";
			for (int Each = 1; Each < ArgumentCount; ++Each)
			{
				const std::string_view Argument = Arguments[Each];
				int Seconds = 0;
				if (Argument.starts_with(Name) && std::from_chars(Argument.data() + Name.size(), Argument.data() + Argument.size(), Seconds).ec == std::errc())
				{
					return Seconds;
				}
			}
			return std::nullopt;
		}

		std::string CrashedText(const std::filesystem::path& Log)
		{
			std::string Text = std::string("Carrotus ") + CARROTUS_VERSION + " has crashed. What you saved is safe.\n\nTo report it, send these files along:\n" + PathText(Log);
#if defined(SDL_PLATFORM_WINDOWS)
			Text += "\n" + PathText(SdlKit::CrashDumpOf(Log));
#endif
			return Text;
		}
	}

	std::unique_ptr<FSdlApp> FSdlApp::Start(int ArgumentCount, const char* const* Arguments)
	{
		if (std::any_of(Arguments, Arguments + ArgumentCount, [](std::string_view Argument) { return Argument == "-Silent"; }))
		{
			// Mixed and played as ever, and heard by nobody.
			SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
		}
		SDL_SetAppMetadata(Title, CARROTUS_VERSION, "io.github.roman215.carrotus");
		if (!SDL_Init(SDL_INIT_VIDEO))
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "SDL cannot start: %s", SDL_GetError());
			return nullptr;
		}
		std::unique_ptr<FSdlApp> App(new FSdlApp(FProgramFiles::Of(ArgumentCount, Arguments)));
		SDL_Log("%s %s", Title, CARROTUS_VERSION);
		for (const FProgramFiles::FLine& Line : App->Files.Told)
		{
			App->Program.Tell(Line.bIsFault ? ETold::Warning : ETold::Note, Line.Text);
		}
		SdlKit::ReportCrashes(App->Files.Log(), Title, CrashedText(App->Files.Log()));
		// The game is played without sound or controllers all the same.
		for (const SDL_InitFlags Devices : {SDL_INIT_AUDIO, SDL_INIT_GAMEPAD})
		{
			if (!SDL_InitSubSystem(Devices))
			{
				SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "No %s here: %s", Devices == SDL_INIT_AUDIO ? "sound" : "controllers", SDL_GetError());
			}
		}
		if (!App->OpenWindow())
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "The game's window cannot be drawn: %s", SDL_GetError());
			SdlKit::ShowMessage(App->Window ? App->Window->Get() : nullptr, Title,
				"Carrotus cannot draw on this computer: its graphics need a driver for Vulkan (Metal on a Mac).\n\nA newer driver from the maker of your graphics card may help.", {"Exit"});
			return nullptr;
		}
		App->Program.OpenSound();
		App->Unattended = SecondsGiven(ArgumentCount, Arguments);
		App->bAsks = !App->Unattended && !SdlKit::IsUnattended();
		App->Program.TellVersion(App->bAsks);
		App->TellOfCrash();
		App->Begin();
		App->LastFrame = SDL_GetTicksNS();
		return App;
	}

	FSdlApp::FSdlApp(FProgramFiles InFiles)
		: Files(std::move(InFiles)), Log(Files.Log()), Program(Files.Profile.SettingsFile()), Games(Program, Files.Games), Run(Program, Games, Files.Profile.Saves, Files.Mods()),
		  Input(Run.PressedKeys())
	{
	}

	FSdlApp::~FSdlApp() { Run.End(); }

	bool FSdlApp::OpenWindow()
	{
		Window = SdlKit::FWindow::Create(Title);
#if defined(SDL_PLATFORM_LINUX)
		if (Window)
		{
			Window->SetIcon(WindowIcon);
		}
#endif
		Gpu = Window ? SdlKit::FWindowGpu::Create(Window->Get()) : nullptr;
		if (!Gpu)
		{
			return false;
		}
		SDL_Log("Drawing through %s", SDL_GetGPUDeviceDriver(Gpu->Device()));
		Gpu->SetVerticalSync(true);
		Renderer = FFrameRenderer::Create(Gpu->Device(), Gpu->Format());
		TouchRenderer = FTouchPadRenderer::Create(Gpu->Device(), Gpu->Format());
		if (!Renderer || !TouchRenderer)
		{
			return false;
		}
		Program.Take(*Window, Input.Controllers());
		Window->Show();
		return true;
	}

	void FSdlApp::TellOfCrash()
	{
#if !defined(SDL_PLATFORM_WINDOWS)
		const auto Before = ReadWholeFile(Log.Before());
		const std::string Text = Before && Before->has_value() ? std::string((*Before)->begin(), (*Before)->end()) : std::string();
		if (bAsks && Text.find(SdlKit::CrashedLine) != std::string::npos)
		{
			SdlKit::ShowMessage(Window->Get(), Title, CrashedText(Log.Before()), {"OK"});
		}
#endif
	}

	bool FSdlApp::Begin()
	{
		Looked = SDL_GetTicksNS();
		if (!Games.Refresh())
		{
			Program.Tell(ETold::Warning, "No game is in " + PathText(Files.Games) + ", the player's folders or among GOG's");
			return false;
		}
		return Run.Begin();
	}

	SDL_AppResult FSdlApp::Iterate()
	{
		const Uint64 Now = SDL_GetTicksNS();
		const double Seconds = SecondsOf(Now - std::exchange(LastFrame, Now));
		const bool bInUse = Window->HasFocus();
		const FDisplayOptions& Display = Program.Settings().Display;
		// A run nobody attends has no window to be in use.
		const bool bHeld = !Unattended && !bInUse && Display.bPauseInBackground;
		Input.Touch().Follow(Window->Get(), Run.IsRunning() ? Run.Playing() : nullptr, Program.Settings(), Now);
		FollowCopy();
		SDL_AppResult Result = Run.IsRunning() ? Play(bHeld) : AwaitGames();
		if (SdlKit::FSoundOutput* const Sound = Program.Sound())
		{
			Sound->SetHeld(bHeld || !Run.IsRunning());
			Sound->SetMuted(!Unattended && !bInUse && !Display.bSoundInBackground);
			Sound->KeepUp();
		}
		if (Result != SDL_APP_CONTINUE)
		{
			return Result;
		}
		FollowPointer();
		if (!Draw())
		{
			SDL_LogError(SDL_LOG_CATEGORY_APPLICATION, "The GPU takes no commands: %s", SDL_GetError());
			SdlKit::ShowMessage(Window->Get(), Title, "Carrotus lost the graphics card and cannot go on. What you saved is safe.", {"Exit"});
			return SDL_APP_FAILURE;
		}
		if (bHeld)
		{
			SDL_Delay(StandingMilliseconds);
		}
		if (Unattended)
		{
			Pace.Count(Seconds, SecondsOf(SDL_GetTicksNS() - Now - Waited));
			*Unattended -= Seconds;
			if (*Unattended <= 0.0)
			{
				SDL_Log("Played for as long as it was to: %s", Pace.Told().c_str());
				return SDL_APP_SUCCESS;
			}
		}
		return SDL_APP_CONTINUE;
	}

	SDL_AppResult FSdlApp::Play(bool bHeld)
	{
		Input.Controllers().KeepUp(SDL_GetTicksNS());
		switch (Run.KeepUp(bHeld))
		{
		case FGameRun::EOutcome::Failed:
			return TellOfProblem();
		case FGameRun::EOutcome::Over:
			return SDL_APP_SUCCESS;
		default:
			Input.Controllers().Shake(bHeld ? FRumbles{} : Run.Playing()->Shaking());
			return SDL_APP_CONTINUE;
		}
	}

	void FSdlApp::BeginCopy()
	{
		// One of them is in each game's folder, whichever edition it is.
		Copy.Begin(PathText(Files.Games), {"mainchar.000", "anims.j2a"});
	}

	void FSdlApp::FollowCopy()
	{
		if (Program.TakeAddGames() && !Copy.IsUnderWay())
		{
			BeginCopy();
		}
		const std::optional<SdlKit::FFolderCopy::EEnd> End = Copy.TakeEnd();
		if (!End || *End == SdlKit::FFolderCopy::EEnd::GivenUp)
		{
			return;
		}
		Games.Refresh();
		Answer = *End == SdlKit::FFolderCopy::EEnd::NothingFound ? "No game Carrotus plays is in that folder."
			: *End == SdlKit::FFolderCopy::EEnd::Failed ? "Not all of the games' files could be copied. Is there room for them?" : "";
		if (Run.IsRunning())
		{
			std::string Text = Answer.empty() ? std::string("These games are here now; the options have a page to switch between them:") : Answer;
			for (const FInstalledEdition& Each : Games.Library().Editions)
			{
				Text += Answer.empty() ? "\n    " + std::string(EditionOf(Each.Edition).Title) : "";
			}
			SdlKit::ShowMessage(Window->Get(), Title, Text, {"OK"});
			Answer.clear();
		}
		else if (Answer.empty())
		{
			Begin();
		}
	}

	SDL_AppResult FSdlApp::AwaitGames()
	{
		if (Copy.IsUnderWay())
		{
			return SDL_APP_CONTINUE;
		}
		if (const std::optional<std::vector<std::string>> Chosen = Dialog.TakeChosen())
		{
			TakeFolder(Chosen->front());
		}
		if (Run.IsRunning() || Dialog.IsOpen())
		{
			return SDL_APP_CONTINUE;
		}
		if (bAsks)
		{
			// One that is there and cannot be played is told of as it is, not asked for.
			return Games.Library().Editions.empty() ? AskForGames() : TellOfProblem();
		}
		if (SDL_GetTicksNS() - Looked >= LookAgain)
		{
			Begin();
		}
		return SDL_APP_CONTINUE;
	}

	SDL_AppResult FSdlApp::AskForGames()
	{
		const bool bCopies = SdlKit::FFolderCopy::IsAvailable();
		const bool bPicks = bCopies || SdlKit::FFileDialog::IsAvailable(SdlKit::FFileDialog::EKind::Folder);
		std::string Text = (Answer.empty() ? "" : Answer + "\n\n") + Games.TextOfMissing();
		if (bCopies)
		{
			Text += "\n\nCopy the game's folder from your computer into this device's Download folder, then choose it here, or a folder that holds all of them. Carrotus copies the games "
				"into its own storage, and you can delete the others afterwards. From a computer they can be put there directly as well:\n" + PathText(Files.Games);
		}
		else
		{
			Text += "\n\nGames installed by GOG are found by themselves. Any other copy can be put, with all of its files, in\n" + PathText(Files.Games);
			Text += bPicks ? "\nor you can point Carrotus to the folder it is in." : "";
		}
		std::vector<std::string> Buttons;
		if (bPicks)
		{
			Buttons.emplace_back("Choose a folder");
		}
		Buttons.emplace_back("Look again");
		Buttons.emplace_back("Exit");
		const int Pressed = SdlKit::ShowMessage(Window->Get(), Title, Text, Buttons);
		Answer.clear();
		if (Pressed < 0)
		{
			bAsks = false;
		}
		else if (Pressed == static_cast<int>(Buttons.size()) - 1)
		{
			return SDL_APP_SUCCESS;
		}
		else if (bCopies && Pressed == 0)
		{
			BeginCopy();
		}
		else if (bPicks && Pressed == 0)
		{
			Dialog.Open(SdlKit::FFileDialog::EKind::Folder, Window->Get(), PathText(Files.Games));
		}
		else
		{
			Begin();
		}
		return SDL_APP_CONTINUE;
	}

	SDL_AppResult FSdlApp::TellOfProblem()
	{
		const int Pressed = SdlKit::ShowMessage(Window->Get(), Title, Run.Problem(), {"Start again", "Exit"});
		if (Pressed != 0)
		{
			return Pressed < 0 ? SDL_APP_FAILURE : SDL_APP_SUCCESS;
		}
		Begin();
		return SDL_APP_CONTINUE;
	}

	void FSdlApp::TakeFolder(const std::string& Folder)
	{
		if (Games.AddFolder(std::filesystem::path(std::u8string(Folder.begin(), Folder.end()))))
		{
			Run.Begin();
		}
		else
		{
			Answer = "No game Carrotus plays is in " + Folder + ".";
		}
	}

	void FSdlApp::FollowPointer()
	{
		using enum IGameShell::EPointer;
		// Without a game there are only the system's messages, which are worked with as in any other program.
		const IGameShell::EPointer Pointer = Run.IsRunning() ? Run.Playing()->Pointer() : Mouse;
		if (std::exchange(bShowsPointer, Pointer == Mouse) != bShowsPointer)
		{
			bShowsPointer ? SDL_ShowCursor() : SDL_HideCursor();
		}
		std::optional<FPointerPlace> Place;
		if (Pointer != None && SDL_GetMouseFocus() == Window->Get())
		{
			float X = 0.0f, Y = 0.0f;
			SDL_GetMouseState(&X, &Y);
			const float Density = SDL_GetWindowPixelDensity(Window->Get());
			Place = FPointerPlace{static_cast<int32>(std::floor(X * Density)), static_cast<int32>(std::floor(Y * Density))};
		}
		Run.PressedKeys().PointAt(Place);
	}

	bool FSdlApp::Draw()
	{
		const Uint64 Asked = SDL_GetTicksNS();
		return Gpu->Draw([&](SDL_GPUCommandBuffer* Commands, SDL_GPUTexture* Target, int Width, int Height)
		{
			Waited = SDL_GetTicksNS() - Asked;
			const FDrawnInto Output{Target, Width, Height};
			if (!Run.IsRunning())
			{
				FFrameRenderer::DrawNothing(Commands, Output);
				return;
			}
			const FFrameShown Shown = Run.Show({Width, Height});
			Renderer->Draw(Commands, Shown, Run.Playing()->Scale(), Output);
			if (Input.Touch().IsShown())
			{
				TouchRenderer->Draw(Commands, Input.Touch().Pad(), static_cast<float>(Program.Settings().Touch.Strength) / FTouchOptions::MostStrength, Output);
			}
		});
	}

	SDL_AppResult FSdlApp::HandleEvent(const SDL_Event& Event)
	{
		if (Event.type == SDL_EVENT_QUIT)
		{
			return SDL_APP_SUCCESS;
		}
		// Alt and Enter, as in the Unreal version.
		if (Event.type == SDL_EVENT_KEY_DOWN && Event.key.scancode == SDL_SCANCODE_RETURN && (Event.key.mod & SDL_KMOD_ALT) != 0)
		{
			if (!Event.key.repeat)
			{
				Program.ToggleFullScreen();
			}
			return SDL_APP_CONTINUE;
		}
		// Without a window anybody sees, the controllers there are belong to what the player plays meanwhile.
		if (Event.type != SDL_EVENT_GAMEPAD_ADDED || !SdlKit::IsUnattended())
		{
			Input.HandleEvent(Event);
		}
		return SDL_APP_CONTINUE;
	}
}
