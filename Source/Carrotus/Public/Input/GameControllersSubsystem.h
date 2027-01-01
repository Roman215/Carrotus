#pragma once

#include "CoreMinimal.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Input/ControllerKinds.h"
#include "Input/ControllerSlots.h"
#include "Input/Rumble.h"
#include "Subsystems/GameInstanceSubsystem.h"

#include "GameControllersSubsystem.generated.h"

/** The controllers there are, by the numbers the game knows them by. It tells the game that runs when one comes or goes. */
UCLASS()
class CARROTUS_API UGameControllersSubsystem final : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Not those of a program that nobody attends: they belong to what the player plays meanwhile. */
	static bool AreOurs();
	/** The last number for one that is too many. */
	int32 NumberOf(FInputDeviceId Device) const;
	bool IsThere(int32 Number) const;
	Carrotus::EControllerKind KindOf(int32 Number) const;

	/** They shake so for this frame. The engine stills its first player's in each. */
	void Shake(const Carrotus::FRumbles& Rumbles);

private:
	void ConnectionChanged(EInputDeviceConnectionState State, FPlatformUserId User, FInputDeviceId Device);

	Carrotus::FControllerSlots Slots;
	FDelegateHandle Changes;
};
