#include "Shell/GameLibrarySubsystem.h"

#include "Engine/GameInstance.h"
#include "Misc/Paths.h"
#include "Shell/PlayerFolders.h"
#include "Shell/PlayerSettingsSubsystem.h"

namespace
{
	/** The port's own folder for games: beside the packaged game, or in the project's folder. */
	FString GamesFolder()
	{
		// A packaged game's root holds its executable; the project's folder lies a level below it.
		const FString Beside = FPlatformProperties::RequiresCookedData() ? FPaths::RootDir() : FPaths::ProjectDir();
		return FPaths::ConvertRelativePathToFull(FPaths::Combine(Beside, TEXT("Games")));
	}
}

void UGameLibrarySubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Collection.InitializeDependency<UPlayerSettingsSubsystem>();
	Port = std::make_unique<FUnrealProgram>(*GetGameInstance());
	Found = std::make_unique<Carrotus::FPlayersGames>(*Port, ToPath(GamesFolder()));
}
