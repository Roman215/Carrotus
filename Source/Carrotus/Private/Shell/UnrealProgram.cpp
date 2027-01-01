#include "Shell/UnrealProgram.h"

#include "Audio/GameSoundSubsystem.h"
#include "CarrotusLog.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "Input/GameControllersSubsystem.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"
#include "Shell/EngineWebPages.h"
#include "Shell/GameWindowSubsystem.h"
#include "Shell/PlayerFolders.h"
#include "Shell/PlayerSettingsSubsystem.h"
#include "Shell/UpdateCheck.h"

FUnrealProgram::FUnrealProgram(UGameInstance& InGame) : Game(InGame)
{
	const bool bAttended = !GIsEditor && !IsRunningCommandlet() && !FApp::IsUnattended();
	Web = bAttended ? std::make_unique<FEngineWebPages>() : nullptr;
	Version = std::make_unique<Carrotus::FUpdateCheck>(TCHAR_TO_UTF8(*ProjectVersion()), Web.get(), [this](const std::string& Line) { Tell(Carrotus::ETold::Note, Line); });
	if (Settings().bAsksForUpdates)
	{
		Version->Ask();
	}
}

FUnrealProgram::~FUnrealProgram() = default;

void FUnrealProgram::Tell(Carrotus::ETold What, const std::string& Line)
{
	switch (What)
	{
	case Carrotus::ETold::Trouble:
		UE_LOG(LogCarrotus, Error, TEXT("%s"), UTF8_TO_TCHAR(Line.c_str()));
		break;
	case Carrotus::ETold::Warning:
		UE_LOG(LogCarrotus, Warning, TEXT("%s"), UTF8_TO_TCHAR(Line.c_str()));
		break;
	default:
		UE_LOG(LogCarrotus, Display, TEXT("%s"), UTF8_TO_TCHAR(Line.c_str()));
		break;
	}
}

const Carrotus::FPlayerSettings& FUnrealProgram::Settings() const
{
	return Game.GetSubsystem<UPlayerSettingsSubsystem>()->Settings();
}

void FUnrealProgram::ChangeSettings(const Carrotus::FPlayerSettings& Settings)
{
	Game.GetSubsystem<UPlayerSettingsSubsystem>()->Change(Settings);
}

std::vector<Carrotus::FDisplaySize> FUnrealProgram::WindowSizes() const
{
	return Game.GetSubsystem<UGameWindowSubsystem>()->WindowSizes();
}

Carrotus::FDisplaySize FUnrealProgram::WindowSize() const
{
	return Game.GetSubsystem<UGameWindowSubsystem>()->WindowSize();
}

bool FUnrealProgram::CanShowFiles() const
{
	return PLATFORM_DESKTOP && !IsRunningCommandlet() && !FApp::IsUnattended();
}

void FUnrealProgram::ShowFile(const std::filesystem::path& Path)
{
	const FString Shown = ToText(Path);
	if (IFileManager::Get().DirectoryExists(*Shown))
	{
		FPlatformProcess::ExploreFolder(*Shown);
	}
	else
	{
		FPlatformProcess::LaunchFileInDefaultExternalApplication(*Shown);
	}
}

bool FUnrealProgram::HasController(int32 Number) const
{
	return Game.GetSubsystem<UGameControllersSubsystem>()->IsThere(Number);
}

Carrotus::EControllerKind FUnrealProgram::KindOfController(int32 Number) const
{
	return Game.GetSubsystem<UGameControllersSubsystem>()->KindOf(Number);
}

bool FUnrealProgram::IsCapsLockOn() const
{
	return FSlateApplication::IsInitialized() && FSlateApplication::Get().GetModifierKeys().AreCapsLocked();
}

Carrotus::FDay FUnrealProgram::Today() const
{
	const FDateTime Now = FDateTime::Now();
	return {Now.GetMonth(), Now.GetDay()};
}

void FUnrealProgram::Hear(Carrotus::IGameShell* Shell)
{
	// While the port ends, some of its parts are gone already.
	if (UGameSoundSubsystem* Sound = Game.GetSubsystem<UGameSoundSubsystem>())
	{
		Shell != nullptr ? Sound->Play(*Shell) : Sound->Stop();
	}
	if (UGameControllersSubsystem* Controllers = Game.GetSubsystem<UGameControllersSubsystem>(); Controllers != nullptr && Shell == nullptr)
	{
		Controllers->Shake({});
	}
}
