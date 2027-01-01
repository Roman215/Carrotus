#include "App/SdlProgram.h"

#include "Foundation/PathText.h"
#include "Foundation/WholeFiles.h"
#include "Input/Controllers.h"
#include "Kit/FolderCopy.h"
#include "Kit/SoundOutput.h"
#include "Kit/Window.h"
#include "Shell/GameShell.h"

#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_misc.h>
#include <SDL3/SDL_platform_defines.h>
#include <SDL3/SDL_time.h>

#include <algorithm>
#include <string_view>
#include <utility>

namespace Carrotus::Sdl
{
	namespace
	{
		/** What a program opens a file by. Windows takes the path itself, with all of its letters. */
		std::string AddressOf(const std::filesystem::path& Path)
		{
#if defined(SDL_PLATFORM_WINDOWS)
			return PathText(Path);
#else
			constexpr std::string_view Hex = "0123456789ABCDEF", Plain = "/-_.~";
			std::string Address = "file://";
			for (const char Letter : PathText(Path))
			{
				const auto Byte = static_cast<unsigned char>(Letter);
				if ((Byte < 128 && std::isalnum(Byte) != 0) || Plain.find(Letter) != std::string_view::npos)
				{
					Address += Letter;
				}
				else
				{
					Address += {'%', Hex[Byte / 16], Hex[Byte % 16]};
				}
			}
			return Address;
#endif
		}
	}

	FSdlProgram::FSdlProgram(std::filesystem::path InFile)
		: File(std::move(InFile))
	{
		TResult<std::optional<std::vector<uint8>>> Read = ReadWholeFile(File);
		if (!Read)
		{
			Tell(ETold::Warning, "The settings cannot be read: " + Read.Error().Message);
		}
		else if (*Read)
		{
			Chosen = ReadPlayerSettings(std::string_view(reinterpret_cast<const char*>((*Read)->data()), (*Read)->size()));
		}
		else
		{
			// The first start writes the defaults, so the file lists every setting there is.
			Save();
		}
	}

	FSdlProgram::~FSdlProgram() = default;

	void FSdlProgram::Save()
	{
		const std::string Text = WritePlayerSettings(Chosen);
		if (const std::optional<FError> Failed = ReplaceWholeFile(File, std::span(reinterpret_cast<const uint8*>(Text.data()), Text.size())))
		{
			Tell(ETold::Trouble, PathText(File) + " cannot be written: " + Failed->Message);
		}
	}

	void FSdlProgram::Take(SdlKit::FWindow& InWindow, const FControllers& InControllers)
	{
		Window = &InWindow;
		Controllers = &InControllers;
		StandWindow();
	}

	void FSdlProgram::StandWindow()
	{
		const FDisplayOptions& Display = Chosen.Display;
		Window->SetMode(Display.bFullScreen, {Display.WindowSize.Width, Display.WindowSize.Height}, Window->Display());
	}

	void FSdlProgram::OpenSound()
	{
		Output = SdlKit::FSoundOutput::Open(IGameShell::SoundRate, [this](std::span<std::int16_t> Samples)
		{
			std::ranges::fill(Samples, std::int16_t{0});
			const std::lock_guard Lock(Hearing);
			if (Heard != nullptr)
			{
				Heard->RenderSound(Samples);
			}
		});
		if (Output)
		{
			SDL_Log("Heard through %s", Output->Told().c_str());
		}
		else
		{
			SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "The game is not heard: %s", SDL_GetError());
		}
	}

	void FSdlProgram::Hear(IGameShell* Shell)
	{
		const std::lock_guard Lock(Hearing);
		Heard = Shell;
	}

	void FSdlProgram::Tell(ETold What, const std::string& Line)
	{
		const SDL_LogPriority Priority = What == ETold::Trouble ? SDL_LOG_PRIORITY_ERROR : What == ETold::Warning ? SDL_LOG_PRIORITY_WARN : SDL_LOG_PRIORITY_INFO;
		SDL_LogMessage(SDL_LOG_CATEGORY_APPLICATION, Priority, "%s", Line.c_str());
	}

	void FSdlProgram::ChangeSettings(const FPlayerSettings& Settings)
	{
		const FDisplayOptions Before = std::exchange(Chosen, Settings).Display;
		Save();
		if (Window != nullptr && (Before.bFullScreen != Chosen.Display.bFullScreen || Before.WindowSize != Chosen.Display.WindowSize))
		{
			StandWindow();
		}
	}

	void FSdlProgram::TellVersion(bool bAttended)
	{
		Version.emplace(CARROTUS_VERSION, bAttended ? &Web : nullptr, [this](const std::string& Line) { Tell(ETold::Note, Line); });
		if (Chosen.bAsksForUpdates)
		{
			Version->Ask();
		}
	}

	void FSdlProgram::ToggleFullScreen()
	{
		FPlayerSettings Settings = Chosen;
		Settings.Display.bFullScreen = !Settings.Display.bFullScreen;
		ChangeSettings(Settings);
	}

	std::vector<FDisplaySize> FSdlProgram::WindowSizes() const
	{
		std::vector<FDisplaySize> Sizes;
		if (Window == nullptr || !SdlKit::FWindow::HasFrames())
		{
			return Sizes;
		}
		// The usual ones, those the display can be set to, and those of the monitors that are wider than most.
		constexpr FDisplaySize Usual[] = {{960, 540}, {1280, 720}, {1280, 800}, {1366, 768}, {1600, 900}, {1920, 1080}, {1920, 1200}, {2560, 1080}, {2560, 1440},
			{2560, 1600}, {3200, 1800}, {3440, 1440}, {3840, 1080}, {3840, 1600}, {3840, 2160}, {5120, 1440}, {5120, 2160}, {5120, 2880}, {7680, 4320}};
		const int On = Window->Display();
		const SdlKit::FWindow::FSize Whole = SdlKit::FWindow::DisplaySize(On);
		Sizes.assign(std::begin(Usual), std::end(Usual));
		for (const SdlKit::FWindow::FSize& Mode : SdlKit::FWindow::DisplayModes(On))
		{
			Sizes.push_back({Mode.Width, Mode.Height});
		}
		std::erase_if(Sizes, [&Whole](const FDisplaySize& Size) { return Size.Width < Usual[0].Width || Size.Height < Usual[0].Height || Size.Width > Whole.Width || Size.Height > Whole.Height; });
		std::ranges::sort(Sizes);
		const auto Twice = std::ranges::unique(Sizes);
		Sizes.erase(Twice.begin(), Twice.end());
		return Sizes;
	}

	FDisplaySize FSdlProgram::WindowSize() const
	{
		const SdlKit::FWindow::FSize Size = Window != nullptr ? Window->Size() : SdlKit::FWindow::FSize{};
		return {Size.Width, Size.Height};
	}

	bool FSdlProgram::CanShowFiles() const { return SdlKit::FWindow::HasFrames() && !SdlKit::IsUnattended(); }

	void FSdlProgram::ShowFile(const std::filesystem::path& Path)
	{
		if (!SDL_OpenURL(AddressOf(Path).c_str()))
		{
			SDL_LogWarn(SDL_LOG_CATEGORY_APPLICATION, "%s cannot be shown: %s", PathText(Path).c_str(), SDL_GetError());
		}
	}

	bool FSdlProgram::HasController(int32 Number) const { return Controllers != nullptr && Controllers->IsThere(Number); }
	EControllerKind FSdlProgram::KindOfController(int32 Number) const { return Controllers != nullptr ? Controllers->KindOf(Number) : EControllerKind::Xbox; }
	bool FSdlProgram::CanAddGames() const { return SdlKit::FFolderCopy::IsAvailable(); }
	bool FSdlProgram::IsTouched() const { return !SdlKit::FWindow::HasFrames(); }
	bool FSdlProgram::IsCapsLockOn() const { return (SDL_GetModState() & SDL_KMOD_CAPS) != 0; }

	FDay FSdlProgram::Today() const
	{
		SDL_Time Now = 0;
		SDL_DateTime Date{};
		return SDL_GetCurrentTime(&Now) && SDL_TimeToDateTime(Now, &Date, true) ? FDay{Date.month, Date.day} : FDay{};
	}
}
