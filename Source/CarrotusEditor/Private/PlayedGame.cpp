#include "PlayedGame.h"

#include "DummyViewport.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "ImageUtils.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformFileManager.h"
#include "InputKeyEventArgs.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Presentation/CarrotusViewportClient.h"
#include "RenderingThread.h"
#include "Shell/GameLibrarySubsystem.h"
#include "Shell/GameRunSubsystem.h"
#include "Shell/PlayerSettingsSubsystem.h"

namespace
{
	/** A window that is never shown, drawn into a texture. */
	class FHiddenWindow final : public FDummyViewport
	{
	public:
		FHiddenWindow(UGameViewportClient* Drawn, FIntPoint Size)
		{
			SetViewportClient(Drawn);
			SetInitialSize(Size);
			BeginInitResource(this);
		}

		virtual ~FHiddenWindow() override
		{
			BeginReleaseResource(this);
			FlushRenderingCommands();
		}
	};

	/** The keyboard comes first. */
	FInputDeviceId DeviceOfController(int32 Number)
	{
		return FInputDeviceId::CreateFromInternalId(Number + 1);
	}
}

FPlayedGame::FPlayedGame(FIntPoint Size, const Carrotus::FPlayerSettings& Settings)
	: Game(NewObject<UGameInstance>(GEngine))
{
	Game->AddToRoot();
	Game->InitializeStandalone();
	World = Game->GetWorld();
	Game->GetSubsystem<UPlayerSettingsSubsystem>()->Use(Settings);
	Client = NewObject<UCarrotusViewportClient>(GEngine);
	Client->AddToRoot();
	Client->Init(*Game->GetWorldContext(), Game, false);
	Window = MakeUnique<FHiddenWindow>(Client, Size);
}

FPlayedGame::~FPlayedGame()
{
	for (const FInputDeviceId Device : Connected)
	{
		IPlatformInputDeviceMapper::Get().Internal_SetInputDeviceConnectionState(Device, EInputDeviceConnectionState::Disconnected);
	}
	Window.Reset();
	Client->RemoveFromRoot();
	Game->Shutdown();
	Game->RemoveFromRoot();
	GEngine->DestroyWorldContext(World);
	World->DestroyWorld(false);
}

bool FPlayedGame::Begin(const Carrotus::FGameStart& Start)
{
	const FString Saves = FPaths::Combine(FPaths::ProjectIntermediateDir(), TEXT("PlayedGame"));
	IFileManager::Get().DeleteDirectory(*Saves, false, true);
	if (!FirstSaves.IsEmpty() && !FPlatformFileManager::Get().GetPlatformFile().CopyDirectoryTree(*Saves, *FirstSaves, true))
	{
		return false;
	}
	Run().UseFolders(Saves, Mods.IsEmpty() ? Saves / TEXT("Nobody") : Mods);
	return Game->GetSubsystem<UGameLibrarySubsystem>()->Games().Refresh() && Run().Begin(Start);
}

bool FPlayedGame::Begin(Carrotus::EEdition Edition)
{
	Carrotus::FGameStart Start;
	Start.Edition = Edition;
	return Begin(Start);
}

bool FPlayedGame::BeginLevel(const FString& Level, TOptional<Carrotus::EEdition> Edition)
{
	std::optional<Carrotus::FGameStart> Start = Carrotus::StartInLevel(TCHAR_TO_UTF8(*Level));
	if (Start && Edition)
	{
		Start->PlayIn(*Edition);
	}
	return Start && Begin(*Start);
}

UGameRunSubsystem& FPlayedGame::Run() const
{
	return *Game->GetSubsystem<UGameRunSubsystem>();
}

FIntPoint FPlayedGame::Size() const
{
	return Window->GetSizeXY();
}

FInputDeviceId FPlayedGame::DeviceOf(const FKey& Key, int32 Controller)
{
	if (!Key.IsGamepadKey())
	{
		return INPUTDEVICEID_NONE;
	}
	Connect(Controller + 1);
	return DeviceOfController(Controller);
}

void FPlayedGame::Connect(int32 Controllers)
{
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	for (int32 Number = 0; Number < Controllers; ++Number)
	{
		const FInputDeviceId Device = DeviceOfController(Number);
		if (Mapper.GetInputDeviceConnectionState(Device) != EInputDeviceConnectionState::Connected)
		{
			Mapper.Internal_MapInputDeviceToUser(Device, Mapper.GetPrimaryPlatformUser(), EInputDeviceConnectionState::Connected);
			Connected.Add(Device);
		}
	}
}

void FPlayedGame::Unplug(int32 Controller)
{
	IPlatformInputDeviceMapper::Get().Internal_SetInputDeviceConnectionState(DeviceOfController(Controller), EInputDeviceConnectionState::Disconnected);
}

void FPlayedGame::Press(const FKey& Key, int32 Controller)
{
	Client->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Pressed, 1.0f, -1, DeviceOf(Key, Controller)));
}

void FPlayedGame::Release(const FKey& Key, int32 Controller)
{
	Client->InputKey(FInputKeyEventArgs::CreateSimulated(Key, IE_Released, 0.0f, -1, DeviceOf(Key, Controller)));
}

void FPlayedGame::Type(const FString& Text)
{
	for (const TCHAR Letter : Text)
	{
		Client->InputChar(Window.Get(), 0, Letter);
	}
}

void FPlayedGame::LoseFocus()
{
	Client->LostFocus(Window.Get());
}

void FPlayedGame::Pass(double Seconds, bool bDraws)
{
	constexpr double Frame = 1.0 / 120.0;
	for (double Passed = 0.0; Passed < Seconds; Passed += Frame)
	{
		Run().Advance(Frame);
		if (bDraws)
		{
			Window->Draw(false);
		}
	}
}

double FPlayedGame::TimeOnCard(int32 Times)
{
	constexpr double MicrosecondsPerMillisecond = 1000.0;
	FRenderQueryRHIRef Start, End;
	ENQUEUE_RENDER_COMMAND(StartTiming)([&Start](FRHICommandListImmediate& RHICmdList)
		{
			Start = RHICreateRenderQuery(RQT_AbsoluteTime);
			RHICmdList.EndRenderQuery(Start);
		});
	for (int32 Time = 0; Time < Times; ++Time)
	{
		Window->Draw(false);
	}
	uint64 From = 0, To = 0;
	ENQUEUE_RENDER_COMMAND(EndTiming)([&](FRHICommandListImmediate& RHICmdList)
		{
			End = RHICreateRenderQuery(RQT_AbsoluteTime);
			RHICmdList.EndRenderQuery(End);
			RHICmdList.ImmediateFlush(EImmediateFlushType::FlushRHIThread);
			RHIGetRenderQueryResult(Start, From, true);
			RHIGetRenderQueryResult(End, To, true);
			Start = nullptr;
			End = nullptr;
		});
	FlushRenderingCommands();
	return static_cast<double>(To - From) / MicrosecondsPerMillisecond / Times;
}

TArray<FColor> FPlayedGame::Draw()
{
	Window->Draw(false);
	FlushRenderingCommands();
	TArray<FColor> Pixels;
	Window->ReadPixels(Pixels);
	return Pixels;
}

bool FPlayedGame::SavePng(const FString& Path)
{
	TArray<FColor> Pixels = Draw();
	for (FColor& Pixel : Pixels)
	{
		Pixel.A = 255;
	}
	TArray64<uint8> Png;
	FImageUtils::PNGCompressImageArray(Size().X, Size().Y, Pixels, Png);
	return FFileHelper::SaveArrayToFile(Png, *Path);
}
