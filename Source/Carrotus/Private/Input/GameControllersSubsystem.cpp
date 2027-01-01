#include "Input/GameControllersSubsystem.h"

#include "CarrotusLog.h"
#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GenericPlatform/IInputInterface.h"
#include "Misc/App.h"
#include "Shell/GameRunSubsystem.h"

namespace
{
	/** What its driver calls it. */
	FString NameOf(FInputDeviceId Device)
	{
		const UInputDeviceSubsystem* const Devices = UInputDeviceSubsystem::Get();
		return Devices != nullptr ? Devices->GetInputDeviceHardwareIdentifier(Device).HardwareDeviceIdentifier.ToString() : FString();
	}

	using FUsers = TArray<FPlatformUserId, TInlineAllocator<Carrotus::ControllerCount>>;

	/**
	 * The engine knows a gamepad's motors by its user, and of a user's gamepads runs those of the first it has ever seen
	 * them use, even when that is gone: each controller has a user of its own, one who has used no other if there is any.
	 */
	FPlatformUserId GiveUser(FInputDeviceId Device, const FUsers& Taken)
	{
		IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		const FPlatformUserId Was = Mapper.GetUserForInputDevice(Device);
		FUsers Free;
		for (int32 Index = 0; Index < Carrotus::ControllerCount; ++Index)
		{
			const FPlatformUserId User = Index == 0 ? Mapper.GetPrimaryPlatformUser() : Mapper.GetPlatformUserForUserIndex(Index);
			if (!Taken.Contains(User))
			{
				Free.Insert(User, User == Was ? 0 : Free.Num());
			}
		}
		const auto HasUsedNoOther = [Device, Devices = UInputDeviceSubsystem::Get()](FPlatformUserId User)
		{
			const FInputDeviceId First = Devices != nullptr ? Devices->GetLatestDeviceOfType(User, EHardwareDevicePrimaryType::Gamepad) : INPUTDEVICEID_NONE;
			return !First.IsValid() || First == Device;
		};
		const FPlatformUserId* const Best = Free.FindByPredicate(HasUsedNoOther);
		const FPlatformUserId User = Best != nullptr ? *Best : Free[0];
		if (Was != User && Mapper.GetInputDeviceConnectionState(Device) == EInputDeviceConnectionState::Connected)
		{
			Mapper.Internal_ChangeInputDeviceUserMapping(Device, User, Was);
			// Without it the keys of a user the engine has not had before go nowhere.
			FSlateApplication::Get().SetUserFocusToGameViewport(User.GetInternalId());
		}
		return User;
	}

	/** By what a platform's input interface knows a device's motors. */
	int32 AddressOf(FInputDeviceId Device)
	{
#if PLATFORM_WINDOWS
		IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
		return Mapper.GetUserIndexForPlatformUser(Mapper.GetUserForInputDevice(Device));
#else
		return Device.GetId();
#endif
	}
}

void UGameControllersSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (!AreOurs())
	{
		return;
	}
	IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	TArray<FInputDeviceId> Devices;
	Mapper.GetAllInputDevices(Devices);
	Devices.Sort();
	for (const FInputDeviceId Device : Devices)
	{
		ConnectionChanged(Mapper.GetInputDeviceConnectionState(Device), Mapper.GetUserForInputDevice(Device), Device);
	}
	Changes = Mapper.GetOnInputDeviceConnectionChange().AddUObject(this, &UGameControllersSubsystem::ConnectionChanged);
}

void UGameControllersSubsystem::Deinitialize()
{
	IPlatformInputDeviceMapper::Get().GetOnInputDeviceConnectionChange().Remove(Changes);
	Super::Deinitialize();
}

bool UGameControllersSubsystem::AreOurs()
{
	return GIsEditor || !FApp::IsUnattended();
}

int32 UGameControllersSubsystem::NumberOf(FInputDeviceId Device) const
{
	return Slots.NumberOf(Device.GetId()).value_or(Carrotus::ControllerCount - 1);
}

bool UGameControllersSubsystem::IsThere(int32 Number) const
{
	return Slots.DeviceOf(Number).has_value();
}

Carrotus::EControllerKind UGameControllersSubsystem::KindOf(int32 Number) const
{
	const std::optional<int32> Device = Slots.DeviceOf(Number);
	return Device ? Carrotus::KindOfController(TCHAR_TO_UTF8(*NameOf(FInputDeviceId::CreateFromInternalId(*Device)))) : Carrotus::EControllerKind::Xbox;
}

void UGameControllersSubsystem::Shake(const Carrotus::FRumbles& Rumbles)
{
	IInputInterface* const Input = FSlateApplication::IsInitialized() ? FSlateApplication::Get().GetInputInterface() : nullptr;
	if (Input == nullptr)
	{
		return;
	}
	FUsers Users;
	for (int32 Number = 0; Number < Carrotus::ControllerCount; ++Number)
	{
		if (const std::optional<int32> Found = Slots.DeviceOf(Number))
		{
			const FInputDeviceId Device = FInputDeviceId::CreateFromInternalId(*Found);
			Users.Add(GiveUser(Device, Users));
			FForceFeedbackValues Values;
			Values.LeftLarge = Rumbles[static_cast<std::size_t>(Number)].Large;
			Values.RightSmall = Rumbles[static_cast<std::size_t>(Number)].Small;
			Input->SetForceFeedbackChannelValues(AddressOf(Device), Values);
		}
	}
}

void UGameControllersSubsystem::ConnectionChanged(EInputDeviceConnectionState State, FPlatformUserId, FInputDeviceId Device)
{
	// The first device stands for the keyboard and the mouse.
	if (Device == IPlatformInputDeviceMapper::Get().GetDefaultInputDevice())
	{
		return;
	}
	UGameRunSubsystem* const Run = GetGameInstance()->GetSubsystem<UGameRunSubsystem>();
	if (State == EInputDeviceConnectionState::Connected)
	{
		const bool bIsNew = !Slots.NumberOf(Device.GetId());
		const std::optional<int32> Number = Slots.Connect(Device.GetId());
		if (bIsNew && Number)
		{
			UE_LOG(LogCarrotus, Log, TEXT("Controller %d is %s."), *Number + 1, *NameOf(Device));
			if (Run != nullptr)
			{
				Run->FindController(*Number);
			}
		}
	}
	else if (const std::optional<int32> Number = Slots.Disconnect(Device.GetId()))
	{
		UE_LOG(LogCarrotus, Log, TEXT("Controller %d is gone."), *Number + 1);
		if (Run != nullptr)
		{
			Run->LoseController(*Number);
		}
	}
}
