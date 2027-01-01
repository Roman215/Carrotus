#include "Shell/GameRunSubsystem.h"

#include "Audio/GameSoundSubsystem.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "HAL/PlatformMisc.h"
#include "Input/GameControllersSubsystem.h"
#include "InputCoreTypes.h"
#include "Shell/GameLibrarySubsystem.h"
#include "Shell/GameWindowSubsystem.h"
#include "Shell/MousePointer.h"
#include "Shell/PlayerFolders.h"
#include "Shell/PlayerSettingsSubsystem.h"
#include "UnrealClient.h"

void UGameRunSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UPlayerSettingsSubsystem>();
	Collection.InitializeDependency<UGameLibrarySubsystem>();
	UseFolders(PlayerSavesFolder(), PlayerModsFolder());
	Collection.InitializeDependency<UGameWindowSubsystem>();
	Collection.InitializeDependency<UGameSoundSubsystem>();
	// They tell it at once which of them are there.
	Collection.InitializeDependency<UGameControllersSubsystem>();
}

void UGameRunSubsystem::Deinitialize()
{
	Run->End();
	FollowPointer();
	Run.reset();
	Super::Deinitialize();
}

void UGameRunSubsystem::UseFolders(const FString& Saves, const FString& Mods)
{
	const UGameLibrarySubsystem& Library = *GetGameInstance()->GetSubsystem<UGameLibrarySubsystem>();
	Run = std::make_unique<Carrotus::FGameRun>(Library.Program(), Library.Games(), ToPath(Saves), ToPath(Mods));
}

bool UGameRunSubsystem::Begin(const Carrotus::FGameStart& Start)
{
	return Run->Begin(Start);
}

FString UGameRunSubsystem::Problem() const
{
	return UTF8_TO_TCHAR(Run->Problem().c_str());
}

void UGameRunSubsystem::FollowPointer()
{
	using enum Carrotus::IGameShell::EPointer;
	const UGameInstance& Game = *GetGameInstance();
	const Carrotus::IGameShell::EPointer Pointer = IsRunning() ? Playing()->Pointer() : None;
	if (Pointer != PointerNow)
	{
		PointerNow = Pointer;
		Pointer == Own ? HideMousePointer(Game) : ShowMousePointer(Game, Pointer == Mouse);
	}
	if (!IsRunning())
	{
		return;
	}
	FVector2D Place = FVector2D::ZeroVector;
	const UGameViewportClient* const Viewport = Pointer != None ? Game.GetGameViewportClient() : nullptr;
	const bool bIsOver = Viewport != nullptr && Viewport->GetMousePosition(Place);
	PointAt(bIsOver ? std::optional(Carrotus::FPointerPlace{FMath::FloorToInt32(Place.X), FMath::FloorToInt32(Place.Y)}) : std::nullopt);
}

void UGameRunSubsystem::Press(const FKey& Key, int32 Controller)
{
	Run->PressedKeys().Press(TCHAR_TO_UTF8(*Key.GetFName().ToString()), Controller);
}

void UGameRunSubsystem::Repeat(const FKey& Key, int32 Controller)
{
	Run->PressedKeys().Repeat(TCHAR_TO_UTF8(*Key.GetFName().ToString()), Controller);
}

void UGameRunSubsystem::Release(const FKey& Key, int32 Controller)
{
	Run->PressedKeys().Release(TCHAR_TO_UTF8(*Key.GetFName().ToString()), Controller);
}

void UGameRunSubsystem::Type(TCHAR Letter)
{
	if (Letter == Carrotus::FStepInput::Backspace || (Letter >= TEXT(' ') && Letter <= TEXT('~')))
	{
		Run->PressedKeys().Type(static_cast<char>(Letter));
	}
}

void UGameRunSubsystem::Advance(double Seconds)
{
	Follow(Run->Advance(Seconds));
}

void UGameRunSubsystem::Follow(Carrotus::FGameRun::EOutcome Outcome)
{
	if (Outcome == Carrotus::FGameRun::EOutcome::GoesOn)
	{
		return;
	}
	FollowPointer();
	if (Outcome == Carrotus::FGameRun::EOutcome::Failed)
	{
		OnFailed.Broadcast();
	}
	else
	{
		FPlatformMisc::RequestExit(false);
	}
}

void UGameRunSubsystem::Tick(float)
{
	const bool bHeld = GetGameInstance()->GetSubsystem<UGameWindowSubsystem>()->IsHeldInBackground();
	GetGameInstance()->GetSubsystem<UGameSoundSubsystem>()->SetHeld(bHeld);
	if (!bHeld)
	{
		FollowPointer();
	}
	Follow(Run->KeepUp(bHeld));
	GetGameInstance()->GetSubsystem<UGameControllersSubsystem>()->Shake(IsRunning() && !bHeld ? Playing()->Shaking() : Carrotus::FRumbles{});
}

void UGameRunSubsystem::Draw(FRenderTarget& Target)
{
	const FIntPoint Size = Target.GetSizeXY();
	const Carrotus::FFrameShown Shown = Run->Show({Size.X, Size.Y});
	Drawing.Draw(Shown, Playing()->Scale(), Target);
}

TStatId UGameRunSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UGameRunSubsystem, STATGROUP_Tickables);
}
