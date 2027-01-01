#pragma once

#include "CoreMinimal.h"
// The engine's own procedural wave still overrides a call it has deprecated.
PRAGMA_DISABLE_DEPRECATION_WARNINGS
#include "Sound/SoundWaveProcedural.h"
PRAGMA_ENABLE_DEPRECATION_WARNINGS

#include "GameSoundWave.generated.h"

namespace Carrotus
{
	class IGameShell;
}

/** A game's sound as the audio mixer plays it: asked of the game, a few milliseconds at a time, by a thread of the mixer's. */
UCLASS()
class CARROTUS_API UGameSoundWave final : public USoundWaveProcedural
{
	GENERATED_BODY()

public:
	UGameSoundWave(const FObjectInitializer& ObjectInitializer);

	/** The game that is heard from now on, or none. Once this returns, the one before is asked for nothing more. */
	void SetGame(Carrotus::IGameShell* InGame);

	virtual int32 OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples) override;

private:
	FCriticalSection GameLock;
	Carrotus::IGameShell* Game = nullptr;
};
