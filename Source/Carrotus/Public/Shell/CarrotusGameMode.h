#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"

#include "CarrotusGameMode.generated.h"

class SBorder;
class STextBlock;
struct FNoticeButton;

/** Begins the port: finds the player's games, or tells what is missing and how to put it right until one is there. */
UCLASS()
class ACarrotusGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ACarrotusGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual bool PlayerCanRestart_Implementation(APlayerController* Player) override;

private:
	/** Plays what was found, or tells why it cannot be. */
	void BeginGame();
	void ShowGamesMissing();
	/** The game cannot go on: tells why, and offers to begin again. */
	void ShowFailure();
	void ShowNotice(const FString& Text, TArray<FNoticeButton> Buttons);
	void HideNotice();
	void PickGameFolder();
	/** Looks again while the notice stands, so games put in place meanwhile are found by themselves. */
	void LookForGames();

	TSharedPtr<SBorder> Notice;
	TSharedPtr<STextBlock> NoticeBelow;
	FTimerHandle LookAgain;
	FDelegateHandle Failed;
};
