#include "Input/ControlBindings.h"
#include "Input/HeldKeys.h"
#include "Shell/KeyLabels.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	using FKeys = std::vector<std::string>;
	constexpr EInputFamily Keyboard = EInputFamily::KeyboardAndMouse;
	constexpr EInputFamily Gamepad = EInputFamily::Gamepad;
}

TEST_CASE("The default keys do the shared scheme's actions, each key one action", "[Input]")
{
	const FControlBindings Bindings = FControlBindings::Defaults();
	CHECK(Bindings.ActionOf("Left") == EAction::Left);
	CHECK(Bindings.ActionOf("W") == EAction::Up);
	CHECK(Bindings.ActionOf("Gamepad_LeftStick_Down") == EAction::Down);
	CHECK(Bindings.ActionOf("LeftAlt") == EAction::Jump);
	CHECK(Bindings.ActionOf("SpaceBar") == EAction::Fire);
	CHECK(Bindings.ActionOf("LeftControl") == EAction::NextWeapon);
	CHECK(Bindings.ActionOf("Five") == EAction::Weapon5);
	CHECK(Bindings.ActionOf("Escape", true) == EAction::Menu);
	CHECK(Bindings.ActionOf("Escape", false) == EAction::Cancel);
	CHECK(Bindings.ActionOf("P") == EAction::Pause);
	CHECK(Bindings.ActionOf("Enter") == EAction::Confirm);
	CHECK_FALSE(Bindings.ActionOf("F12"));
	CHECK(Bindings.KeyAt(EAction::Fire, Keyboard, 1) == "L");
	CHECK(Bindings.KeyAt(EAction::Fire, Gamepad, 0) == "Gamepad_FaceButton_Left");
	CHECK(Bindings.Count(EAction::Left, Gamepad) == 2);
}

TEST_CASE("Rebinding a key held elsewhere gives that place the key replaced", "[Input]")
{
	FControlBindings Bindings = FControlBindings::Defaults();
	Bindings.Rebind(EAction::Jump, 0, "SpaceBar");
	CHECK(Bindings.KeyAt(EAction::Jump, Keyboard, 0) == "SpaceBar");
	CHECK(Bindings.KeyAt(EAction::Fire, Keyboard, 0) == "LeftAlt");
	// Into a free slot, the key leaves its old place empty.
	Bindings.Rebind(EAction::Weapon1, 1, "K");
	CHECK(Bindings.Keys(EAction::Weapon1) == FKeys{"One", "K"});
	CHECK(Bindings.Keys(EAction::NextWeapon) == FKeys{"LeftControl", "Gamepad_FaceButton_Top", "Gamepad_FaceButton_Right"});
	// The action's own keys change places.
	Bindings.Rebind(EAction::Weapon1, 0, "K");
	CHECK(Bindings.Keys(EAction::Weapon1) == FKeys{"K", "One"});
	// A gamepad button goes among the gamepad's.
	Bindings.Rebind(EAction::Fire, 0, "Gamepad_RightShoulder");
	CHECK(Bindings.KeyAt(EAction::Fire, Gamepad, 0) == "Gamepad_RightShoulder");
	CHECK(Bindings.KeyAt(EAction::Fire, Keyboard, 0) == "LeftAlt");

	Bindings.Clear(EAction::Weapon1, Keyboard, 0);
	CHECK(Bindings.Keys(EAction::Weapon1) == FKeys{"One"});
	Bindings.ResetFamily(Keyboard);
	CHECK(Bindings.KeyAt(EAction::Jump, Keyboard, 0) == "LeftAlt");
	CHECK(Bindings.KeyAt(EAction::Fire, Gamepad, 0) == "Gamepad_RightShoulder");
	Bindings.ResetFamily(Gamepad);
	CHECK(Bindings == FControlBindings::Defaults());
}

TEST_CASE("A controller's right face button changes the weapon in play and cancels in menus", "[Input]")
{
	constexpr std::string_view Button = "Gamepad_FaceButton_Right";
	FControlBindings Bindings = FControlBindings::Defaults();
	CHECK(Bindings.ActionsOf(Button) == std::vector<EAction>{EAction::NextWeapon, EAction::Cancel});
	CHECK(Bindings.ActionOf(Button, true) == EAction::NextWeapon);
	CHECK(Bindings.ActionOf(Button, false) == EAction::Cancel);
	// Only a play action and a menu action share a key: one used in both takes it from either.
	CHECK(CanShareKey(EAction::NextWeapon, EAction::Cancel));
	CHECK(CanShareKey(EAction::Confirm, EAction::Weapon3));
	CHECK_FALSE(CanShareKey(EAction::Jump, EAction::Cancel));
	CHECK_FALSE(CanShareKey(EAction::NextWeapon, EAction::Weapon1));
	Bindings.Rebind(EAction::Fire, 0, Button);
	CHECK(Bindings.ActionsOf(Button) == std::vector<EAction>{EAction::Fire});
	CHECK(Bindings.Count(EAction::Cancel, Gamepad) == 0);
}

TEST_CASE("A key bound first goes ahead of its family's keys and leaves the action that held it", "[Input]")
{
	FControlBindings Bindings = FControlBindings::Defaults();
	Bindings.BindFirst(EAction::Jump, "A");
	CHECK(Bindings.Keys(EAction::Jump) == FKeys{"A", "LeftAlt", "J", "Gamepad_FaceButton_Bottom"});
	CHECK(Bindings.Keys(EAction::Left) == FKeys{"Left", "Gamepad_DPad_Left", "Gamepad_LeftStick_Left"});
}

TEST_CASE("A step is told of a key pressed and let go before it, and of no other that is up", "[Input]")
{
	constexpr uint32 Fire = FStepInput::Bit(EAction::Fire);
	constexpr uint32 Jump = FStepInput::Bit(EAction::Jump);
	const FControlBindings Bindings = FControlBindings::Defaults();
	FHeldKeys Keys;
	Keys.Press("SpaceBar");
	Keys.Release("SpaceBar");
	Keys.Press("LeftAlt");
	CHECK(Keys.Take(Bindings, true).Held == (Fire | Jump));
	CHECK(Keys.Take(Bindings, true).Held == Jump);
	// Held in the step before, so its release is all that is new.
	Keys.Release("LeftAlt");
	CHECK(Keys.Take(Bindings, true).Held == 0);
	// Two keys of one action, one let go.
	Keys.Press("SpaceBar");
	Keys.Press("L");
	Keys.Release("L");
	CHECK(Keys.Take(Bindings, true).Held == Fire);
	CHECK(Keys.Take(Bindings, true).Held == Fire);
	Keys.ReleaseAll();
	CHECK(Keys.Take(Bindings, true).Held == 0);
	Keys.Press("Gamepad_FaceButton_Right");
	CHECK(Keys.Take(Bindings, true).IsHeld(EAction::NextWeapon));
	CHECK(Keys.Take(Bindings, false).IsHeld(EAction::Cancel));
}

TEST_CASE("A step is told which controller holds what", "[Input]")
{
	constexpr std::string_view Button = "Gamepad_FaceButton_Bottom";
	constexpr uint32 Jump = FStepInput::Bit(EAction::Jump);
	const FControlBindings Bindings = FControlBindings::Defaults();
	using FHeld = std::array<uint32, ControllerCount>;
	FHeldKeys Keys;
	Keys.Press("LeftAlt");
	CHECK(Keys.Take(Bindings, true).HeldByController == FHeld{});
	Keys.Press(Button, 0);
	Keys.Press(Button, 2);
	FStepInput Input = Keys.Take(Bindings, true);
	CHECK(Input.Held == Jump);
	CHECK(Input.HeldByController == FHeld{Jump, 0, Jump});
	// The same button of another controller is another key.
	Keys.Release(Button, 0);
	CHECK(Keys.Take(Bindings, true).HeldByController == FHeld{0, 0, Jump});
	CHECK(Keys.Take(Bindings, true).LatestController == 2);
	Keys.Press("Enter");
	CHECK_FALSE(Keys.Take(Bindings, true).LatestController);
	Keys.Press(Button, 1);
	CHECK(Keys.Take(Bindings, true).LatestController == 1);
	CHECK(Keys.Take(Bindings, true).LatestController == 1);
	Keys.Release(Button, 1);
	// More controllers than can play share the last one's place.
	Keys.Press(Button, ControllerCount + 3);
	CHECK(Keys.Take(Bindings, true).HeldByController == FHeld{0, 0, Jump, Jump});
}

TEST_CASE("A step is told which keys were pressed, repeated and typed since the last one", "[Input]")
{
	const FControlBindings Bindings = FControlBindings::Defaults();
	FHeldKeys Keys;
	const auto Pressed = [&]
	{
		const FStepInput Input = Keys.Take(Bindings, false);
		return FKeys(Input.KeysPressed.begin(), Input.KeysPressed.end());
	};
	Keys.Press("Down");
	Keys.Press("Down");
	CHECK(Pressed() == FKeys{"Down"});
	CHECK(Pressed().empty());
	// Only what is held can be repeated.
	Keys.Repeat("Down");
	Keys.Repeat("Up");
	CHECK(Pressed() == FKeys{"Down"});
	Keys.Type('j');
	Keys.Type('\b');
	CHECK(Keys.Take(Bindings, false).Typed == "j\b");
	CHECK(Keys.Take(Bindings, false).Typed.empty());
	Keys.Press("Q");
	Keys.Type('q');
	Keys.ReleaseAll();
	const FStepInput Input = Keys.Take(Bindings, false);
	CHECK(Input.KeysHeld.empty());
	CHECK(Input.KeysPressed.empty());
	CHECK(Input.Typed.empty());
}

TEST_CASE("Held keys are repeated where that leads on, never where it leads back", "[Input]")
{
	const FControlBindings Bindings = FControlBindings::Defaults();
	const auto IsRepeated = [&Bindings](std::string_view Key, int32 Controller = 0)
	{
		FHeldKeys Keys;
		Keys.Press(Key, Controller);
		CHECK(Keys.Take(Bindings, false).KeysPressed.size() == 1);
		Keys.Repeat(Key, Controller);
		return !Keys.Take(Bindings, false).KeysPressed.empty();
	};
	for (const std::string_view Key : {"Down", "Enter", "SpaceBar", "PageDown", "W", "Gamepad_DPad_Down", "Gamepad_LeftStick_Right"})
	{
		CAPTURE(Key);
		CHECK(IsRepeated(Key));
	}
	CHECK(IsRepeated("Gamepad_DPad_Down", 2));
	for (const std::string_view Key : {"Escape", "Q", "Gamepad_FaceButton_Right", "Gamepad_FaceButton_Bottom", "Gamepad_Special_Right"})
	{
		CAPTURE(Key);
		CHECK_FALSE(IsRepeated(Key));
	}
}

TEST_CASE("What did its work in a menu does nothing in play before it is pressed again", "[Input]")
{
	const FControlBindings Bindings = FControlBindings::Defaults();
	struct FCase
	{
		std::string_view Key;
		EAction InPlay;
		bool bCounts;
	};
	for (const auto& [Key, InPlay, bCounts] : {FCase{"Gamepad_FaceButton_Right", EAction::NextWeapon, false}, {"Gamepad_FaceButton_Bottom", EAction::Jump, false},
			 {"SpaceBar", EAction::Fire, false}, {"Right", EAction::Right, true}, {"LeftShift", EAction::Run, true}, {"LeftAlt", EAction::Jump, true}})
	{
		CAPTURE(Key);
		FHeldKeys Keys;
		Keys.Press(Key, 0);
		Keys.Take(Bindings, false);
		FStepInput Input = Keys.Take(Bindings, true);
		CHECK(Input.IsHeld(InPlay) == bCounts);
		CHECK(Input.HeldByController[0] == (bCounts && Key.starts_with("Gamepad") ? FStepInput::Bit(InPlay) : 0));
		CHECK(Input.KeysHeld.size() == (bCounts ? 1 : 0));
		// It is still down for whoever opens a menu.
		CHECK(Keys.Take(Bindings, false).KeysHeld.size() == 1);
		Keys.Release(Key);
		Keys.Press(Key);
		CHECK(Keys.Take(Bindings, true).IsHeld(InPlay));
		// Held since before the menu, it goes on.
		Keys.Take(Bindings, false);
		CHECK(Keys.Take(Bindings, true).IsHeld(InPlay));
	}
}

TEST_CASE("Every key has a short name", "[Input]")
{
	CHECK(KeyLabel("LeftAlt") == "Alt");
	CHECK(KeyLabel("Q") == "Q");
	CHECK(KeyLabel("F11") == "F11");
	CHECK(KeyLabel("Gamepad_LeftStick_Right") == "L-Right");
	CHECK(KeyLabel("Gamepad_FaceButton_Left") == "X");
	CHECK(KeyLabel("SomethingNoKeyboardHas") == "Somethin");
	const FControlBindings Bindings = FControlBindings::Defaults();
	for (int32 Action = 0; Action < ActionCount; ++Action)
	{
		for (const std::string& Key : Bindings.Keys(static_cast<EAction>(Action)))
		{
			const std::string Label = KeyLabel(Key);
			CHECK_FALSE(Label.empty());
			CHECK(Label.size() <= 8);
		}
	}
}
