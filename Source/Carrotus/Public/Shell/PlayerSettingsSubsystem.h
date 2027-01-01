#pragma once

#include "CoreMinimal.h"
#include "Settings/PlayerSettings.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "PlayerSettingsSubsystem.generated.h"

/**
 * The player's settings, kept as text in the platform's standard folder for a user's settings: read as the game starts
 * and written whole whenever they change (a new file put in the old one's place, so a write cut short leaves the old
 * settings).
 */
UCLASS()
class CARROTUS_API UPlayerSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	DECLARE_MULTICAST_DELEGATE(FOnSettingsChanged);

	/** The settings' file: Carrotus's folder among the user's settings (PlayerSettingsFolder). */
	static FString SettingsFile();

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	const Carrotus::FPlayerSettings& Settings() const { return Current; }

	/** The player changed the settings: they are written at once and whatever follows them is told. */
	void Change(const Carrotus::FPlayerSettings& Settings);

	/** Settings for this run alone: from now on nothing is written, whatever changes. */
	void Use(const Carrotus::FPlayerSettings& Settings);

	/** Told after every change to the settings. */
	FOnSettingsChanged OnSettingsChanged;

private:
	void Save() const;

	Carrotus::FPlayerSettings Current;
	bool bIsKept = true;
};
