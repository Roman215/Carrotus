#include "Input/ControllerKinds.h"
#include "Input/ControllerSlots.h"
#include "Input/HeldKeys.h"
#include "Shell/KeyLabels.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("A controller's name tells whose buttons it has", "[Input]")
{
	CHECK(KindOfController("XInputController") == EControllerKind::Xbox);
	CHECK(KindOfController("DualSense") == EControllerKind::PlayStation);
	CHECK(KindOfController("PS4 Controller") == EControllerKind::PlayStation);
	CHECK(KindOfController("Nintendo Switch Pro Controller") == EControllerKind::Nintendo);
	CHECK(KindOfController("Steam Deck Controller") == EControllerKind::SteamDeck);
	CHECK(KindOfController("") == EControllerKind::Xbox);
	CHECK(KindNamed(EButtonNames::Automatic, EControllerKind::Nintendo) == EControllerKind::Nintendo);
	CHECK(KindNamed(EButtonNames::Xbox, EControllerKind::Nintendo) == EControllerKind::Xbox);
	CHECK(KindNamed(EButtonNames::SteamDeck, EControllerKind::Xbox) == EControllerKind::SteamDeck);
}

TEST_CASE("A button is called what is printed on it", "[Input]")
{
	CHECK(KeyLabel("Gamepad_FaceButton_Bottom") == "A");
	CHECK(KeyLabel("Gamepad_FaceButton_Bottom", EControllerKind::PlayStation) == "Cross");
	CHECK(KeyLabel("Gamepad_FaceButton_Bottom", EControllerKind::Nintendo) == "B");
	CHECK(KeyLabel("Gamepad_RightTrigger", EControllerKind::PlayStation) == "R2");
	CHECK(KeyLabel("Gamepad_Special_Right", EControllerKind::Nintendo) == "Plus");
	CHECK(KeyLabel("Gamepad_DPad_Up", EControllerKind::PlayStation) == "D-Up");
	CHECK(KeyLabel("LeftAlt", EControllerKind::PlayStation) == "Alt");
	const FControlBindings Bindings = FControlBindings::Defaults();
	for (const EControllerKind Kind : {EControllerKind::Xbox, EControllerKind::PlayStation, EControllerKind::Nintendo, EControllerKind::SteamDeck})
	{
		for (int32 Action = 0; Action < ActionCount; ++Action)
		{
			for (const std::string& Key : Bindings.Keys(static_cast<EAction>(Action)))
			{
				CHECK_FALSE(KeyLabel(Key, Kind).empty());
				CHECK(KeyLabel(Key, Kind).size() <= 8);
			}
		}
	}
}

TEST_CASE("Controllers keep their numbers, and one that comes takes the place of one that went", "[Input]")
{
	FControllerSlots Slots;
	CHECK(Slots.Connect(7) == 0);
	CHECK(Slots.Connect(3) == 1);
	CHECK(Slots.Connect(7) == 0);
	CHECK(Slots.NumberOf(3) == 1);
	CHECK(Slots.DeviceOf(1) == 3);
	CHECK_FALSE(Slots.DeviceOf(2));

	// Out and in again, it is the same player's.
	CHECK(Slots.Disconnect(7) == 0);
	CHECK_FALSE(Slots.DeviceOf(0));
	CHECK_FALSE(Slots.NumberOf(7));
	CHECK_FALSE(Slots.Disconnect(7));
	CHECK(Slots.Connect(7) == 0);

	// So is another in its stead; the first one then gets the next that is free.
	Slots.Disconnect(7);
	CHECK(Slots.Connect(9) == 0);
	CHECK(Slots.Connect(7) == 2);
	CHECK(Slots.Connect(11) == 3);
	CHECK_FALSE(Slots.Connect(12));
	CHECK_FALSE(Slots.NumberOf(12));
}

TEST_CASE("Nothing is held on a controller that is gone, and the game is told until something is pressed", "[Input]")
{
	const FControlBindings Bindings = FControlBindings::Defaults();
	FHeldKeys Keys;
	Keys.Press("Right");
	Keys.Press("Gamepad_FaceButton_Left", 1);
	Keys.Press("Gamepad_FaceButton_Bottom", 2);
	Keys.Take(Bindings, true);
	Keys.Lose(2);
	FStepInput Input = Keys.Take(Bindings, true);
	CHECK(Input.IsHeld(EAction::Right));
	CHECK(Input.IsHeld(EAction::Fire));
	CHECK_FALSE(Input.IsHeld(EAction::Jump));
	CHECK(Input.Lost.All == 0b100);
	CHECK(Input.Lost.InUse == 0b100);
	CHECK_FALSE(Input.LatestController);
	CHECK(Input.UsedController == 2);
	Keys.Lose(3);
	Input = Keys.Take(Bindings, true);
	CHECK(Input.Lost.All == 0b1100);
	CHECK(Input.Lost.InUse == 0b100);
	Keys.Find(3);
	CHECK(Keys.Take(Bindings, true).Lost.InUse == 0b100);
	Keys.Find(2);
	CHECK(Keys.Take(Bindings, true).Lost.All == 0);

	Keys.Press("Gamepad_DPad_Up", 0);
	Keys.Lose(1);
	Input = Keys.Take(Bindings, true);
	CHECK(Input.Lost.All == 0b10);
	CHECK(Input.Lost.InUse == 0);
	CHECK(Input.LatestController == 0);
	Keys.Press("Left");
	CHECK(Keys.Take(Bindings, true).Lost.All == 0);
}
