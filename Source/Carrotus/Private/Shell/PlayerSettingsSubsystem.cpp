#include "Shell/PlayerSettingsSubsystem.h"

#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Shell/PlayerFolders.h"

FString UPlayerSettingsSubsystem::SettingsFile()
{
	return FPaths::Combine(PlayerSettingsFolder(), TEXT("Settings.txt"));
}

void UPlayerSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	FString Text;
	if (FFileHelper::LoadFileToString(Text, *SettingsFile()))
	{
		Current = Carrotus::ReadPlayerSettings(TCHAR_TO_UTF8(*Text));
	}
	else
	{
		// The first start writes the defaults, so the file lists every setting there is.
		Save();
	}
}

void UPlayerSettingsSubsystem::Change(const Carrotus::FPlayerSettings& Settings)
{
	Current = Settings;
	Save();
	OnSettingsChanged.Broadcast();
}

void UPlayerSettingsSubsystem::Use(const Carrotus::FPlayerSettings& Settings)
{
	bIsKept = false;
	Current = Settings;
	OnSettingsChanged.Broadcast();
}

void UPlayerSettingsSubsystem::Save() const
{
	if (bIsKept)
	{
		const std::string Text = Carrotus::WritePlayerSettings(Current);
		WriteFileWhole(SettingsFile(), std::span(reinterpret_cast<const uint8*>(Text.data()), Text.size()));
	}
}
