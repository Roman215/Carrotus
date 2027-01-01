#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameSoundSubsystem.generated.h"

class UAudioComponent;
class UGameSoundWave;

namespace Carrotus
{
	class IGameShell;
}

/** Lets the game be heard. Without an audio device, as in a run without a window, nothing is played and the game goes on as it would. */
UCLASS()
class CARROTUS_API UGameSoundSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Plays a game's sound, which has to stop before the game is gone. */
	void Play(Carrotus::IGameShell& Game);
	void Stop();
	/** Holds the sound where it is, nothing heard, or lets it go on. */
	void SetHeld(bool bInHeld);

	virtual void Deinitialize() override;

private:
	bool bHeld = false;

	UPROPERTY(Transient)
	TObjectPtr<UGameSoundWave> Wave;
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Output;
};
