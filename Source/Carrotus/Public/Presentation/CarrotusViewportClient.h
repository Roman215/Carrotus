#pragma once

#include "CoreMinimal.h"
#include "Engine/GameViewportClient.h"

#include "CarrotusViewportClient.generated.h"

/** Draws the game's own picture instead of a world's, and hands it the player's keys. */
UCLASS()
class CARROTUS_API UCarrotusViewportClient : public UGameViewportClient
{
	GENERATED_BODY()

public:
	virtual void Init(FWorldContext& WorldContext, UGameInstance* OwningGameInstance, bool bCreateNewAudioDevice = true) override;
	virtual void Draw(FViewport* InViewport, FCanvas* SceneCanvas) override;
	virtual bool InputKey(const FInputKeyEventArgs& EventArgs) override;
	virtual bool InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character) override;
	virtual void LostFocus(FViewport* InViewport) override;
};
