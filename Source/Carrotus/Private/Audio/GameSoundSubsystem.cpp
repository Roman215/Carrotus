#include "Audio/GameSoundSubsystem.h"

#include "Audio/GameSoundWave.h"
#include "AudioDevice.h"
#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

void UGameSoundSubsystem::Play(Carrotus::IGameShell& Game)
{
	Stop();
	const UWorld* World = GetGameInstance()->GetWorld();
	if (World == nullptr || !World->GetAudioDevice().IsValid())
	{
		return;
	}
	Wave = NewObject<UGameSoundWave>(this);
	Wave->SetGame(&Game);
	Output = UGameplayStatics::CreateSound2D(GetGameInstance(), Wave, 1.0f, 1.0f, 0.0f, nullptr, true, false);
	if (Output != nullptr)
	{
		Output->Play();
		Output->SetPaused(bHeld);
	}
}

void UGameSoundSubsystem::Stop()
{
	if (Output != nullptr)
	{
		Output->Stop();
		Output = nullptr;
	}
	if (Wave != nullptr)
	{
		Wave->SetGame(nullptr);
		Wave = nullptr;
	}
}

void UGameSoundSubsystem::SetHeld(bool bInHeld)
{
	if (bHeld == bInHeld)
	{
		return;
	}
	bHeld = bInHeld;
	if (Output != nullptr)
	{
		Output->SetPaused(bHeld);
	}
}

void UGameSoundSubsystem::Deinitialize()
{
	Stop();
	Super::Deinitialize();
}
