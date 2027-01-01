#include "Presentation/CarrotusViewportClient.h"

#include "CanvasTypes.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/GameControllersSubsystem.h"
#include "Shell/GameRunSubsystem.h"
#include "Shell/GameWindowSubsystem.h"
#include "UnrealClient.h"

namespace
{
	/** The game being played; none before it has begun. */
	UGameRunSubsystem* RunOf(const UGameViewportClient& Client)
	{
		const UGameInstance* Game = Client.GetGameInstance();
		UGameRunSubsystem* Run = Game != nullptr ? Game->GetSubsystem<UGameRunSubsystem>() : nullptr;
		return Run != nullptr && Run->IsRunning() ? Run : nullptr;
	}
}

void UCarrotusViewportClient::Init(FWorldContext& WorldContext, UGameInstance* OwningGameInstance, bool bCreateNewAudioDevice)
{
	Super::Init(WorldContext, OwningGameInstance, bCreateNewAudioDevice);
	bDisableWorldRendering = true;
}

void UCarrotusViewportClient::Draw(FViewport* InViewport, FCanvas* SceneCanvas)
{
	// Without world rendering this only clears the viewport and queues the engine's own overlays.
	Super::Draw(InViewport, SceneCanvas);
	if (UGameRunSubsystem* Run = RunOf(*this))
	{
		Run->Draw(*InViewport);
	}
	else
	{
		SceneCanvas->Clear(FLinearColor::Black);
	}
}

bool UCarrotusViewportClient::InputKey(const FInputKeyEventArgs& EventArgs)
{
	if (EventArgs.Key == EKeys::Enter && EventArgs.Event == IE_Pressed && FSlateApplication::Get().GetModifierKeys().IsAltDown())
	{
		GetGameInstance()->GetSubsystem<UGameWindowSubsystem>()->ToggleFullScreen();
		return true;
	}
	if (EventArgs.Key.IsGamepadKey() && !UGameControllersSubsystem::AreOurs())
	{
		return true;
	}
	UGameRunSubsystem* Run = RunOf(*this);
	if (Run == nullptr)
	{
		return Super::InputKey(EventArgs);
	}
	const int32 Controller = EventArgs.Key.IsGamepadKey() ? GetGameInstance()->GetSubsystem<UGameControllersSubsystem>()->NumberOf(EventArgs.InputDevice) : 0;
	switch (EventArgs.Event)
	{
	case IE_Pressed:
	// A mouse's button pressed again quickly comes as this alone: it is a press like any other.
	case IE_DoubleClick:
		Run->Press(EventArgs.Key, Controller);
		break;
	case IE_Repeat:
		Run->Repeat(EventArgs.Key, Controller);
		break;
	case IE_Released:
		Run->Release(EventArgs.Key, Controller);
		break;
	default:
		break;
	}
	return true;
}

bool UCarrotusViewportClient::InputChar(FViewport* InViewport, int32 ControllerId, TCHAR Character)
{
	UGameRunSubsystem* Run = RunOf(*this);
	if (Run == nullptr)
	{
		return Super::InputChar(InViewport, ControllerId, Character);
	}
	Run->Type(Character);
	return true;
}

void UCarrotusViewportClient::LostFocus(FViewport* InViewport)
{
	Super::LostFocus(InViewport);
	if (UGameRunSubsystem* Run = RunOf(*this))
	{
		Run->ReleaseAll();
	}
}
