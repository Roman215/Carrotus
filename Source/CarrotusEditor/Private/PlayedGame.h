#pragma once

#include "CoreMinimal.h"
#include "Library/Editions.h"
#include "Settings/PlayerSettings.h"
#include "Shell/GameRun.h"

class FDummyViewport;
class UCarrotusViewportClient;
class UGameInstance;
class UGameRunSubsystem;
class UWorld;
struct FKey;

/** The game as its window runs it, but for the window: keys are pressed by the caller, time passes as told, and what the
 * window would show is read back. The player's own settings and saves are neither read nor written: its files
 * begin empty, or as copies of others. */
class FPlayedGame
{
public:
	FPlayedGame(FIntPoint Size, const Carrotus::FPlayerSettings& Settings = {});
	~FPlayedGame();

	/** Saves to begin with, a folder for each edition; none unless told. */
	void TakeSaves(const FString& Folder) { FirstSaves = Folder; }
	/** A folder with mods and own files in it, as the player has them; none unless told. */
	void TakeMods(const FString& Folder) { Mods = Folder; }
	/** Finds the player's games and begins one; false without it. */
	bool Begin(Carrotus::EEdition Edition = Carrotus::EEdition::Jazz1);
	/** Begins right in a level, of the edition named if that is one of the same game. */
	bool BeginLevel(const FString& Level, TOptional<Carrotus::EEdition> Edition = {});

	/** So many controllers are there from now on. */
	void Connect(int32 Controllers);
	/** One of them is pulled out; it is back with the next key pressed on it. */
	void Unplug(int32 Controller);
	/** On one of the controllers, which is there from then on, if it is a key of one. */
	void Press(const FKey& Key, int32 Controller = 0);
	void Release(const FKey& Key, int32 Controller = 0);
	void Type(const FString& Text);
	void LoseFocus();
	/** Time passes a display's frame at a time, each of them drawn when asked. */
	void Pass(double Seconds, bool bDraws = false);

	TArray<FColor> Draw();
	bool SavePng(const FString& Path);
	/** How many milliseconds the card takes for the picture there is now, over so many times. */
	double TimeOnCard(int32 Times);

	UGameRunSubsystem& Run() const;
	FIntPoint Size() const;

private:
	bool Begin(const Carrotus::FGameStart& Start);
	/** What a key is on: nothing in particular but for a controller's, which is connected when it is first used. */
	FInputDeviceId DeviceOf(const FKey& Key, int32 Controller);

	TArray<FInputDeviceId> Connected;
	FString FirstSaves;
	FString Mods;

	UGameInstance* Game = nullptr;
	UWorld* World = nullptr;
	UCarrotusViewportClient* Client = nullptr;
	TUniquePtr<FDummyViewport> Window;
};
