#include "Audio/GameSoundWave.h"

#include "Misc/ScopeLock.h"
#include "Shell/GameShell.h"

UGameSoundWave::UGameSoundWave(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	constexpr int32 FramesAtATime = 512;

	NumChannels = 2;
	SetSampleRate(Carrotus::IGameShell::SoundRate);
	Duration = INDEFINITELY_LOOPING_DURATION;
	bLooping = true;
	// The engine's desktop default makes 85 ms at a time, which every sound would wait through before it is heard.
	NumSamplesToGeneratePerCallback = FramesAtATime * NumChannels;
	// The game's sound goes on while it is silent.
	VirtualizationMode = EVirtualizationMode::PlayWhenSilent;
	bCanProcessAsync = true;
}

void UGameSoundWave::SetGame(Carrotus::IGameShell* InGame)
{
	const FScopeLock Lock(&GameLock);
	Game = InGame;
}

int32 UGameSoundWave::OnGeneratePCMAudio(TArray<uint8>& OutAudio, int32 NumSamples)
{
	OutAudio.Reset();
	OutAudio.AddZeroed(NumSamples * sizeof(int16));
	const FScopeLock Lock(&GameLock);
	if (Game != nullptr)
	{
		Game->RenderSound(std::span<int16>(reinterpret_cast<int16*>(OutAudio.GetData()), NumSamples));
	}
	return NumSamples;
}
