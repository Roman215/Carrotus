#include "Shell/CarrotusGameMode.h"

#include "CarrotusLog.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMisc.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Shell/FolderPicker.h"
#include "Shell/GameLibrarySubsystem.h"
#include "Shell/GameNotice.h"
#include "Shell/GameRunSubsystem.h"
#include "Shell/MousePointer.h"
#include "Shell/PlayerFolders.h"
#include "TimerManager.h"

namespace
{
	constexpr float LookAgainSeconds = 2.0f;

	/** -Level=... begins in a level, for trying things out. */
	Carrotus::FGameStart StartFromCommandLine()
	{
#if !UE_BUILD_SHIPPING
		FString Written;
		if (FParse::Value(FCommandLine::Get(), TEXT("-Level="), Written, false))
		{
			return Carrotus::StartInLevel(TCHAR_TO_UTF8(*Written)).value_or(Carrotus::FGameStart());
		}
#endif
		return {};
	}
}

ACarrotusGameMode::ACarrotusGameMode()
{
	DefaultPawnClass = nullptr;
}

bool ACarrotusGameMode::PlayerCanRestart_Implementation(APlayerController*)
{
	return false;
}

void ACarrotusGameMode::BeginPlay()
{
	Super::BeginPlay();
	// Nothing in the world moves by physics: its scene is never stepped.
	GetWorld()->bShouldSimulatePhysics = false;
	Failed = GetGameInstance()->GetSubsystem<UGameRunSubsystem>()->OnFailed.AddUObject(this, &ACarrotusGameMode::ShowFailure);
	Carrotus::FPlayersGames& Games = GetGameInstance()->GetSubsystem<UGameLibrarySubsystem>()->Games();
	if (Games.Refresh())
	{
		BeginGame();
		return;
	}
	UE_LOG(LogCarrotus, Error, TEXT("No game is in %s, the player's folders or among GOG's"), *ToText(Games.GamesFolder()));
	ShowGamesMissing();
	GetWorldTimerManager().SetTimer(LookAgain, this, &ACarrotusGameMode::LookForGames, LookAgainSeconds, true);
}

void ACarrotusGameMode::BeginGame()
{
	UGameRunSubsystem* Run = GetGameInstance()->GetSubsystem<UGameRunSubsystem>();
	if (!Run->Begin(StartFromCommandLine()))
	{
		ShowNotice(Run->Problem(), {});
	}
}

void ACarrotusGameMode::ShowFailure()
{
	const auto BeginAgain = [this]()
	{
		HideNotice();
		if (!GetGameInstance()->GetSubsystem<UGameRunSubsystem>()->Begin())
		{
			ShowFailure();
		}
	};
	ShowNotice(GetGameInstance()->GetSubsystem<UGameRunSubsystem>()->Problem(),
		{{FText::FromString(TEXT("Start again")), BeginAgain},
			{FText::FromString(TEXT("Exit")), []() { FPlatformMisc::RequestExit(false); }}});
}

void ACarrotusGameMode::ShowGamesMissing()
{
	const bool bPicks = CanPickFolder();
	const Carrotus::FPlayersGames& Games = GetGameInstance()->GetSubsystem<UGameLibrarySubsystem>()->Games();
	FString Folder = ToText(Games.GamesFolder());
	FPaths::MakePlatformFilename(Folder);
	FString Text = UTF8_TO_TCHAR(Games.TextOfMissing().c_str());
	Text += TEXT("\n\nGames installed by GOG are found by themselves. Any other copy can be put, with all of its files, in\n") + Folder;
	Text += bPicks ? TEXT("\nor you can point Carrotus to the folder it is in.") : TEXT("");
	TArray<FNoticeButton> Buttons;
	if (bPicks)
	{
		Buttons.Add({FText::FromString(TEXT("Choose a folder")), [this]() { PickGameFolder(); }});
	}
	ShowNotice(Text, MoveTemp(Buttons));
}

void ACarrotusGameMode::ShowNotice(const FString& Text, TArray<FNoticeButton> Buttons)
{
	const FGameNotice Shown = MakeGameNotice(FText::FromString(Text), MoveTemp(Buttons));
	Notice = Shown.Widget;
	NoticeBelow = Shown.Below;
	if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
	{
		Viewport->AddViewportWidgetContent(Shown.Widget);
	}
	// The button is pressed with the mouse's pointer, or with a key or a controller's button: it takes the focus.
	ShowMousePointer(*GetGameInstance(), true);
	if (!Shown.Buttons.IsEmpty())
	{
		FSlateApplication::Get().SetAllUserFocus(Shown.Buttons[0], EFocusCause::SetDirectly);
	}
}

void ACarrotusGameMode::HideNotice()
{
	if (Notice.IsValid())
	{
		if (UGameViewportClient* Viewport = GetWorld()->GetGameViewport())
		{
			Viewport->RemoveViewportWidgetContent(Notice.ToSharedRef());
		}
		ShowMousePointer(*GetGameInstance(), false);
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
	Notice.Reset();
	NoticeBelow.Reset();
}

void ACarrotusGameMode::PickGameFolder()
{
	const TOptional<FString> Picked = PickFolder(FText::FromString(TEXT("The folder your copy of the game is in")));
	if (!Picked)
	{
		return;
	}
	if (GetGameInstance()->GetSubsystem<UGameLibrarySubsystem>()->Games().AddFolder(ToPath(*Picked)))
	{
		GetWorldTimerManager().ClearTimer(LookAgain);
		HideNotice();
		BeginGame();
		return;
	}
	if (NoticeBelow.IsValid())
	{
		NoticeBelow->SetText(FText::FromString(FString::Printf(TEXT("No game Carrotus plays is in %s."), **Picked)));
	}
}

void ACarrotusGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(LookAgain);
	GetGameInstance()->GetSubsystem<UGameRunSubsystem>()->OnFailed.Remove(Failed);
	HideNotice();
	Super::EndPlay(EndPlayReason);
}

void ACarrotusGameMode::LookForGames()
{
	if (GetGameInstance()->GetSubsystem<UGameLibrarySubsystem>()->Games().Refresh())
	{
		GetWorldTimerManager().ClearTimer(LookAgain);
		HideNotice();
		BeginGame();
	}
}
