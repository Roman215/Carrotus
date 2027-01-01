#include "Support/FirstShell.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

TEST_CASE("Volumes turned in play are kept once, when the key is let go", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);
	const FSoundOptions Before = Host.Chosen.Sound;
	Run.Press("Equals");
	Run.Press("LeftBracket");
	Run.Step(20);
	CHECK(Host.Changes == 0);
	Run.Release("Equals");
	Run.Release("LeftBracket");
	Run.Step(20);
	CHECK(Host.Changes == 1);
	CHECK(Host.Chosen.Sound.MusicVolume > Before.MusicVolume);
	CHECK(Host.Chosen.Sound.EffectVolume < Before.EffectVolume);
}

TEST_CASE("The options page changes the settings and binds keys", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Others = {EEdition::HolidayHare95, EEdition::Jazz2};
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	const auto Down = [&](int32 Count)
	{
		for (int32 Done = 0; Done < Count; ++Done)
		{
			Run.Tap("Down");
		}
	};
	Down(3);
	Run.Tap("Enter", 30);
	SECTION("Display")
	{
		Run.Tap("Enter", 30);
		// The window can be set only as long as there is one.
		Down(1);
		Run.Tap("Right");
		CHECK(Host.Chosen.Display.WindowSize == FDisplaySize{1920, 1080});
		Run.Tap("Right");
		CHECK(Host.Chosen.Display.WindowSize == FDisplaySize{1920, 1080});
		Run.Tap("Left");
		Run.Tap("Left");
		CHECK(Host.Chosen.Display.WindowSize == FDisplaySize{1280, 720});
		Run.Tap("Up");
		Run.Tap("Enter");
		CHECK(Host.Chosen.Display.bFullScreen);
		Down(1);
		Run.Tap("Left");
		CHECK(Host.Chosen.Display.ViewWidth == EViewWidth::Original);
	}
	SECTION("Controls")
	{
		Down(2);
		Run.Tap("Enter", 30);
		Down(4);
		Run.Tap("Enter");
		Run.Tap("Gamepad_FaceButton_Top");
		Run.Tap("Q");
		CHECK(Host.Chosen.Controls.KeyAt(EAction::Jump, EInputFamily::KeyboardAndMouse, 0) == "Q");
		// Escape leaves a place as it was, and the page only when no key is waited for.
		Run.Tap("Enter");
		Run.Tap("Escape");
		CHECK(Host.Changes == 1);
		Run.Tap("Left");
		Run.Tap("Enter");
		Run.Tap("Gamepad_FaceButton_Top");
		CHECK(Host.Chosen.Controls.KeyAt(EAction::Jump, EInputFamily::Gamepad, 0) == "Gamepad_FaceButton_Top");
		// Whose names the buttons are called by, whether a controller shakes, then the defaults of the keyboard, then of the controller.
		Down(10);
		Run.Tap("Enter");
		CHECK(Host.Chosen.ButtonNames == EButtonNames::Xbox);
		Run.Tap("Left");
		Run.Tap("Left");
		CHECK(Host.Chosen.ButtonNames == EButtonNames::SteamDeck);
		Down(1);
		Run.Tap("Enter");
		CHECK_FALSE(Host.Chosen.bVibration);
		Down(1);
		Run.Tap("Enter");
		CHECK(Host.Chosen.Controls.KeyAt(EAction::Jump, EInputFamily::KeyboardAndMouse, 0) == "LeftAlt");
		CHECK(Host.Chosen.Controls != FControlBindings::Defaults());
		Down(1);
		Run.Tap("Enter");
		CHECK(Host.Chosen.Controls == FControlBindings::Defaults());
	}
	SECTION("Another game")
	{
		Down(4);
		Run.Tap("Enter", 30);
		Down(1);
		Run.Tap("Enter");
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == EEdition::Jazz2);
		CHECK_FALSE(Host.WentTo->Visit);
	}
}

TEST_CASE("The options can be reached from within a level, which goes on after them", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(100);
	const uint32 Sheet = Run.Game->SheetNumber();
	Run.Tap("Escape", WindowOpens);
	Run.Tap("Up");
	Run.Tap("Up");
	Run.Tap("Enter", 30);
	CHECK_FALSE(ShowsLevel(Run));
	CHECK_FALSE(Run.Game->IsPlaying());
	CHECK(Run.Brightness() > 0.2);
	// The song goes on meanwhile, and the levels' sounds do not get lost.
	CHECK(Run.Loudness(3) > 1000);
	Run.Tap("Enter", 30);
	Run.Tap("Enter");
	CHECK(Host.Chosen.Display.bFullScreen);
	Run.Tap("Escape");
	Run.Tap("Escape", 10);
	CHECK(ShowsLevel(Run));
	CHECK(Run.Game->IsPlaying());
	CHECK(Run.Game->SheetNumber() == Sheet);
	Run.Step(5);
	CHECK(Run.Game->Previous() != nullptr);
}
