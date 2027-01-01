#pragma once

#include "CoreMinimal.h"
#include "Shell/PlayersGames.h"
#include "Shell/UnrealProgram.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include <memory>

#include "GameLibrarySubsystem.generated.h"

/** The games the player has, and the port around them as the core asks for it. */
UCLASS()
class CARROTUS_API UGameLibrarySubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	Carrotus::FPlayersGames& Games() const { return *Found; }
	Carrotus::IGameProgram& Program() const { return *Port; }

private:
	std::unique_ptr<FUnrealProgram> Port;
	std::unique_ptr<Carrotus::FPlayersGames> Found;
};
