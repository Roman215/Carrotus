#include "Shell/GameWindowSubsystem.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericApplication.h"
#include "Misc/App.h"
#include "RHI.h"
#include "Shell/PlayerSettingsSubsystem.h"
#include "UnrealClient.h"

#include <algorithm>

namespace
{
	/** The editor's windows are the editor's, and a tool that draws nothing has none. */
	bool HasOwnWindow()
	{
		return !GIsEditor && !IsRunningCommandlet() && FApp::CanEverRender();
	}
}

void UGameWindowSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	UPlayerSettingsSubsystem* Settings = Collection.InitializeDependency<UPlayerSettingsSubsystem>();
	SettingsChanged = Settings->OnSettingsChanged.AddUObject(this, &UGameWindowSubsystem::Follow);
	Follow();
}

void UGameWindowSubsystem::Deinitialize()
{
	if (UPlayerSettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UPlayerSettingsSubsystem>())
	{
		Settings->OnSettingsChanged.Remove(SettingsChanged);
	}
	Super::Deinitialize();
}

std::vector<Carrotus::FDisplaySize> UGameWindowSubsystem::WindowSizes() const
{
	std::vector<Carrotus::FDisplaySize> Sizes;
	if (!HasOwnWindow())
	{
		return Sizes;
	}
	FDisplayMetrics Metrics;
	FDisplayMetrics::RebuildDisplayMetrics(Metrics);
	FScreenResolutionArray Resolutions;
	if (RHIGetAvailableResolutions(Resolutions, true))
	{
		for (const FScreenResolutionRHI& Resolution : Resolutions)
		{
			const Carrotus::FDisplaySize Size{static_cast<int32>(Resolution.Width), static_cast<int32>(Resolution.Height)};
			if (Size.Width <= Metrics.PrimaryDisplayWidth && Size.Height <= Metrics.PrimaryDisplayHeight)
			{
				Sizes.push_back(Size);
			}
		}
	}
	std::sort(Sizes.begin(), Sizes.end());
	Sizes.erase(std::unique(Sizes.begin(), Sizes.end()), Sizes.end());
	return Sizes;
}

Carrotus::FDisplaySize UGameWindowSubsystem::WindowSize() const
{
	const UGameViewportClient* Client = GetGameInstance()->GetGameViewportClient();
	if (Client == nullptr || Client->Viewport == nullptr)
	{
		return {};
	}
	const FIntPoint Size = Client->Viewport->GetSizeXY();
	return {Size.X, Size.Y};
}

void UGameWindowSubsystem::ToggleFullScreen()
{
	UPlayerSettingsSubsystem* Player = GetGameInstance()->GetSubsystem<UPlayerSettingsSubsystem>();
	Carrotus::FPlayerSettings Settings = Player->Settings();
	Settings.Display.bFullScreen = !Settings.Display.bFullScreen;
	Player->Change(Settings);
}

bool UGameWindowSubsystem::IsHeldInBackground() const
{
	// A run nobody attends has no window to be in use.
	return HasOwnWindow() && !FApp::IsUnattended() && GetGameInstance()->GetSubsystem<UPlayerSettingsSubsystem>()->Settings().Display.bPauseInBackground
		&& !FApp::HasFocus();
}

void UGameWindowSubsystem::Follow()
{
	const Carrotus::FDisplayOptions& Display = GetGameInstance()->GetSubsystem<UPlayerSettingsSubsystem>()->Settings().Display;
	FApp::SetUnfocusedVolumeMultiplier(Display.bSoundInBackground ? 1.0f : 0.0f);
	const Carrotus::FDisplaySize Chosen = Display.WindowSize;
	UGameUserSettings* Window = GEngine != nullptr ? GEngine->GetGameUserSettings() : nullptr;
	if ((Chosen == Followed && Display.bFullScreen == bFollowedFullScreen) || Window == nullptr || !HasOwnWindow())
	{
		return;
	}
	Followed = Chosen;
	bFollowedFullScreen = Display.bFullScreen;
	FIntPoint Size = Window->GetDesktopResolution();
	EWindowMode::Type Mode = EWindowMode::WindowedFullscreen;
	if (!Display.bFullScreen)
	{
		// A window of the chosen size, or of three quarters of the display until one is chosen.
		Size = Chosen.IsSet() ? FIntPoint(Chosen.Width, Chosen.Height) : Size * 3 / 4;
		Mode = EWindowMode::Windowed;
	}
	if (Window->GetScreenResolution() == Size && Window->GetFullscreenMode() == Mode)
	{
		return;
	}
	Window->SetScreenResolution(Size);
	Window->SetFullscreenMode(Mode);
	Window->ApplyResolutionSettings(false);
	// Kept with the engine's own window settings too, so the next start opens the window at this size.
	Window->SaveSettings();
}
