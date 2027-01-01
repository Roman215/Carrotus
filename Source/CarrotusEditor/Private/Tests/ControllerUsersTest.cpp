#include "Engine/GameInstance.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "GenericPlatform/InputDeviceRegistry.h"
#include "Input/GameControllersSubsystem.h"
#include "InputCoreTypes.h"
#include "Misc/AutomationTest.h"
#include "PlayedGame.h"
#include "Shell/GameRunSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	/** A controller as Windows' own driver tells the engine of it, gone again with the test. */
	class FPluggedIn
	{
	public:
		explicit FPluggedIn(int32 Number) : Id(FInputDeviceId::CreateFromInternalId(Number))
		{
			FInputDeviceDescriptor Told;
			Told.HardwareDeviceHandle = Id;
			Told.InputDeviceName = TEXT("XInputInterface");
			Told.HardwareDeviceIdentifier = TEXT("XInputController");
			FInputDeviceRegistry::RegisterDevice(Told);
			Mapper().Internal_MapInputDeviceToUser(Id, Mapper().GetPlatformUserForNewlyConnectedDevice(), EInputDeviceConnectionState::Connected);
		}

		~FPluggedIn() { Mapper().Internal_MapInputDeviceToUser(Id, Mapper().GetUserForUnpairedInputDevices(), EInputDeviceConnectionState::Disconnected); }

		FPluggedIn(const FPluggedIn&) = delete;
		FPluggedIn& operator=(const FPluggedIn&) = delete;

		void Use() const
		{
			const FKeyEvent Key(EKeys::Gamepad_FaceButton_Bottom, FModifierKeysState(), Id, false, 0, 0, User().GetInternalId());
			FSlateApplication::Get().ProcessKeyDownEvent(Key);
			FSlateApplication::Get().ProcessKeyUpEvent(Key);
		}

		/** The engine runs the motors of this one alone of all its user has. */
		bool IsShaken() const { return UInputDeviceSubsystem::Get()->GetLatestDeviceOfType(User(), EHardwareDevicePrimaryType::Gamepad) == Id; }

		const FInputDeviceId Id;

	private:
		static IPlatformInputDeviceMapper& Mapper() { return IPlatformInputDeviceMapper::Get(); }
		FPlatformUserId User() const { return Mapper().GetUserForInputDevice(Id); }
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FControllerUsersTest, "Carrotus.Input.AControllerShakesInThePlaceOfOneThatIsGone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FControllerUsersTest::RunTest(const FString&)
{
	const FPlayedGame Game(FIntPoint(640, 400));
	UGameControllersSubsystem& Controllers = *Game.Run().GetGameInstance()->GetSubsystem<UGameControllersSubsystem>();
	// Numbers that no other test has for its controllers.
	constexpr int32 First = 21;
	const FPluggedIn Stays(First);
	// Whoever runs this may have controllers of their own, which come first.
	int32 Number = 0;
	{
		const FPluggedIn Goes(First + 1);
		Number = Controllers.NumberOf(Goes.Id);
		Controllers.Shake({});
		Stays.Use();
		Goes.Use();
		TestTrue(TEXT("The first of two controllers is shaken"), Stays.IsShaken());
		TestTrue(TEXT("The second is"), Goes.IsShaken());
	}
	const FPluggedIn Comes(First + 2);
	TestEqual(TEXT("The number of the one that comes"), Controllers.NumberOf(Comes.Id), Number);
	Controllers.Shake({});
	Comes.Use();
	TestTrue(TEXT("The one that comes for it is shaken"), Comes.IsShaken());
	TestTrue(TEXT("and still the first"), Stays.IsShaken());
	return true;
}

#endif
