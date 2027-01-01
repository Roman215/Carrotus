#include "Shell/MousePointer.h"

#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"

void ShowMousePointer(const UGameInstance& Game, bool bShows)
{
	APlayerController* const Controller = Game.GetFirstLocalPlayerController();
	if (Controller == nullptr)
	{
		return;
	}
	Controller->SetShowMouseCursor(bShows);
	if (bShows)
	{
		FInputModeGameAndUI Mode;
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		Mode.SetHideCursorDuringCapture(false);
		Controller->SetInputMode(Mode);
	}
	else
	{
		Controller->SetInputMode(FInputModeGameOnly());
	}
}

void HideMousePointer(const UGameInstance& Game)
{
	if (APlayerController* const Controller = Game.GetFirstLocalPlayerController())
	{
		Controller->SetShowMouseCursor(false);
	}
}
