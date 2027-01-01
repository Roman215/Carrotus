#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Shell/Shell.h"
#include "Support/PlayerGames.h"
#include "Support/ShellRun.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <string>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	constexpr int32 LongWait = 1500;

	/** What stands between two views is drawn on a layer of its own. */
	constexpr std::size_t BarLayers = 1;

	Tests::FShellRun Open(Tests::FMadeUpHost& Host, FDisplaySize Size, std::optional<FStartAt> StartAt = {})
	{
		TResult<std::unique_ptr<IGameShell>> Shell = FShell::Open(*Tests::PlayerGames().Find(EEdition::Jazz1), Host, StartAt);
		REQUIRE(Shell);
		Shell.Value()->SetArea(Size);
		return Tests::FShellRun(std::move(Shell.Value()), Host);
	}

	void WaitForPlay(Tests::FShellRun& Run)
	{
		for (int32 Step = 0; Step < LongWait && !Run.Game->IsPlaying(); ++Step)
		{
			Run.Step();
		}
		REQUIRE(Run.Game->IsPlaying());
		Run.Step(100);
	}

	FStartAt Together(std::vector<EHero> Heroes)
	{
		FStartAt Start{0, 0};
		Start.Party.Count = static_cast<int32>(Heroes.size());
		std::ranges::copy(Heroes, Start.Party.Heroes.begin());
		return Start;
	}

	std::vector<FInstalledEdition> BothGames()
	{
		return {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	}

	/** In how many of the views somebody or something has colours of the second game's. */
	int32 ViewsWithGuests(const Tests::FShellRun& Run, std::size_t Players)
	{
		const FFrame& Frame = Run.Game->Latest();
		const std::size_t SetsOfView = (Frame.Colours.size() - (Players > 1 ? 1 : 0)) / Players;
		int32 Views = 0;
		for (std::size_t Player = 0; Player < Players; ++Player)
		{
			const std::size_t Theirs = Player * SetsOfView + IGuest::OwnColours;
			Views += SetsOfView > IGuest::OwnColours && std::ranges::any_of(Frame.Items, [&](const FFrameItem& Item) { return Item.Ink.Colours == Theirs; }) ? 1 : 0;
		}
		return Views;
	}

	/** Where the level is seen from in one of so many views. */
	int32 CameraOf(const Tests::FShellRun& Run, std::size_t Player, std::size_t Players)
	{
		const std::vector<FFrameLayer>& Layers = Run.Game->Latest().Layers;
		const std::size_t InView = (Layers.size() - BarLayers) / Players;
		CHECK(InView * Players + BarLayers == Layers.size());
		const std::span<const FFrameLayer> Own = std::span(Layers).subspan(Player * InView, InView);
		return std::ranges::max(Own, {}, &FFrameLayer::X).X;
	}
}

TEST_CASE("Two at one keyboard each move with their own keys in their own view", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 0;
	Tests::FShellRun Run = Open(Host, {640, 800}, Together({EHero::Jazz, EHero::Jazz}));
	WaitForPlay(Run);
	const auto Cameras = [&Run] { return std::array{CameraOf(Run, 0, 2), CameraOf(Run, 1, 2)}; };
	const std::array Before = Cameras();
	const auto Walk = [&Run](std::string_view Key)
	{
		Run.Press(Key);
		Run.Step(150);
		Run.Release(Key);
		Run.Step(40);
	};
	Walk("D");
	const std::array Between = Cameras();
	CHECK(Between[0] == Before[0]);
	CHECK(Between[1] > Before[1] + 20);
	Walk("Right");
	const std::array After = Cameras();
	CHECK(After[0] > Between[0] + 20);
	// An enemy may have thrown them back.
	CHECK(After[1] <= Between[1]);
	CHECK(Run.Brightness() > 0.9);
}

TEST_CASE("Views stand where the screen has the most room for them", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	struct FScreen
	{
		int32 Players;
		FDisplaySize Size;
		FViewGrid Grid;
	};
	for (const FScreen& Screen : {FScreen{2, {1920, 1080}, {1, 2}}, FScreen{2, {5120, 1440}, {2, 1}}, FScreen{3, {5120, 1440}, {3, 1}}, FScreen{4, {5120, 1440}, {2, 2}},
			 FScreen{4, {1920, 1080}, {2, 2}}})
	{
		CAPTURE(Screen.Players, Screen.Size.Width);
		Tests::FMadeUpHost Host;
		Tests::FShellRun Run = Open(Host, Screen.Size, Together(std::vector(static_cast<std::size_t>(Screen.Players), EHero::Jazz)));
		WaitForPlay(Run);
		const FFrame& Frame = Run.Game->Latest();
		const FPixelScale Scale = Run.Game->Scale();
		// Nothing but whole pixels, and hardly any place without a picture.
		CHECK(Frame.Width * Scale.X <= Screen.Size.Width);
		CHECK(Frame.Height * Scale.Y <= Screen.Size.Height);
		CHECK(Frame.Width * Scale.X > Screen.Size.Width - 2 * Screen.Grid.Across * Scale.X);
		CHECK(Frame.Height * Scale.Y > Screen.Size.Height - Screen.Grid.Down * Scale.Y);
		const auto Bars = std::ranges::count_if(Frame.Items, [&](const FFrameItem& Item) { return Item.Layer + BarLayers == Frame.Layers.size(); });
		CHECK(Bars == Screen.Grid.Across + Screen.Grid.Down - 2);
	}
}

TEST_CASE("One page after the other asks who plays, and a saved game keeps them", "[Jazz1][Jazz2][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = BothGames();
	Host.Controllers = 1;
	Tests::FShellRun Run = Open(Host, {1600, 900});
	Run.Step(100);
	Run.Tap("Escape", 100);
	const auto Down = [&Run](int32 Lines)
	{
		for (int32 Line = 0; Line < Lines; ++Line)
		{
			Run.Tap("Down", 20);
		}
	};
	Run.Tap("Enter", 60);
	// Two on one keyboard and one with a controller are the most there can be, and then it is one again.
	Down(4);
	Run.Tap("Right", 30);
	Run.Tap("Right", 30);
	Run.Tap("Right", 30);
	Run.Tap("Right", 30);
	Down(1);
	// The first takes the controller, the second gets what is left.
	Run.Tap("Left", 30);
	CHECK(Host.Chosen.SecondGame.Players[0].Controls == EControlSet::FirstController);
	CHECK(Host.Chosen.SecondGame.Players[1].Controls == EControlSet::Keyboard);
	Run.Tap("Right", 30);
	CHECK(Host.Chosen.SecondGame.Players[0].Controls == EControlSet::Keyboard);
	CHECK(Host.Chosen.SecondGame.Players[1].Controls == EControlSet::FirstController);
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	// Lori, and then Spaz.
	Run.Tap("Enter", 60);
	Down(2);
	Run.Tap("Enter", 100);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	CHECK(ViewsWithGuests(Run, 2) == 2);
	Run.Tap("F6", 40);
	Run.Tap("Enter");
	Run.Type("Two");
	Run.Step(20);
	Run.Tap("Enter", 50);
	REQUIRE(Host.Files.contains("SAVE.0"));
	const TResult<FSavedGame> Saved = ReadSavedGame(Host.Files.at("SAVE.0"));
	REQUIRE(Saved);
	CHECK(Saved->Party.Count == 2);
	CHECK(Saved->Party.Of(0) == EHero::Lori);
	CHECK(Saved->Party.Of(1) == EHero::Spaz);

	// Who plays alone goes on with it together.
	Tests::FShellRun Later = Open(Host, {1600, 900}, FStartAt{0, 0});
	WaitForPlay(Later);
	CHECK(ViewsWithGuests(Later, 1) == 0);
	Later.Tap("F5", 40);
	Later.Tap("Enter", 100);
	WaitForPlay(Later);
	CHECK(ViewsWithGuests(Later, 2) == 2);
	CHECK_FALSE(Later.Game->Failure());
}

TEST_CASE("With a controller for each of two nobody needs the keyboard, and the button pressed says whose is whose", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	constexpr std::string_view Button = "Gamepad_FaceButton_Bottom";
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	Tests::FShellRun Run = Open(Host, {640, 800});
	Run.Step(100);
	Run.Tap("Escape", 100);
	Run.Tap("Enter", 60);
	Run.Tap("Down", 20);
	Run.Tap("Right", 30);
	Run.Tap("Down", 20);
	const auto ControlsAre = [&Host](EControlSet First, EControlSet Second)
	{
		const auto& Options = Host.Chosen.SecondGame;
		return Options.bControlsChosen && Options.Players[0].Controls == First && Options.Players[1].Controls == Second;
	};
	CHECK_FALSE(Host.Chosen.SecondGame.bControlsChosen);
	Run.TapOn(1, Button, 30);
	CHECK(ControlsAre(ControllerSet(1), ControllerSet(0)));
	Run.TapOn(0, Button, 30);
	CHECK(ControlsAre(ControllerSet(0), ControllerSet(1)));
	// Their own leads on, as any other key does.
	Run.TapOn(0, Button, 30);
	CHECK(ControlsAre(ControllerSet(1), ControllerSet(0)));
	Run.Tap("Enter", 30);
	CHECK(ControlsAre(EControlSet::Keyboard, ControllerSet(0)));
	Run.TapOn(1, Button, 30);
	CHECK(ControlsAre(ControllerSet(1), ControllerSet(0)));
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	// The first player's controller does not become the second one's: it leads past the set the first one has.
	Run.Tap("Down", 20);
	Run.TapOn(1, Button, 30);
	CHECK(ControlsAre(ControllerSet(1), EControlSet::Keyboard));
	Run.TapOn(0, Button, 30);
	CHECK(ControlsAre(ControllerSet(1), ControllerSet(0)));
	Run.Tap("Up", 20);
	Run.Tap("Enter", 100);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	const auto Cameras = [&Run] { return std::array{CameraOf(Run, 0, 2), CameraOf(Run, 1, 2)}; };
	const std::array Before = Cameras();
	Run.Press("Gamepad_DPad_Right", 0);
	Run.Step(150);
	Run.Release("Gamepad_DPad_Right", 0);
	Run.Step(40);
	const std::array After = Cameras();
	CHECK(After[0] == Before[0]);
	CHECK(After[1] > Before[1] + 20);
}

TEST_CASE("Going back from a player's page leads to the one before", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 0;
	Tests::FShellRun Run = Open(Host, {1600, 900});
	Run.Step(100);
	Run.Tap("Escape", 100);
	Run.Tap("Enter", 60);
	Run.Tap("Down", 20);
	Run.Tap("Right", 30);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	Run.Tap("Escape", 60);
	// On the first page again, where it can be only one after all.
	Run.Tap("Down", 20);
	Run.Tap("Right", 30);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 100);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	// A game of one has nothing on it that parts views.
	CHECK(Run.Game->Latest().Width * Run.Game->Scale().X >= 1600);
}

TEST_CASE("Each of several has their own HUD of the second game, and options change all of them", "[Jazz1][Jazz2][Shell][Party][Hud]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = BothGames();
	Host.Controllers = 2;
	Tests::FShellRun Run = Open(Host, {5120, 1440}, Together({EHero::Jazz, EHero::Spaz, EHero::Lori, EHero::SecondJazz}));
	WaitForPlay(Run);
	CHECK(ViewsWithGuests(Run, 4) == 4);
	const auto LayersInFront = [&Run]
	{
		const std::vector<FFrameLayer>& Layers = Run.Game->Latest().Layers;
		return Layers[(Layers.size() - BarLayers) / 4 - 1].Window.Height;
	};
	const int32 PanelHeight = LayersInFront();
	const uint32 Sheet = Run.Game->SheetNumber();
	Run.Tap("Escape", 60);
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 60);
	for (int32 Line = 0; Line < 4; ++Line)
	{
		Run.Tap("Down", 20);
	}
	// Past the game's own, which it has at first as well.
	Run.Tap("Enter", 30);
	Run.Tap("Enter", 30);
	CHECK(Host.Chosen.Display.FirstHud == EHud::SecondGame);
	Run.Tap("Escape", 60);
	Run.Tap("Escape", 100);
	REQUIRE(Run.Game->IsPlaying());
	CHECK(Run.Game->SheetNumber() != Sheet);
	// The panel lies along the foot of a view, the other HUD over all of it.
	CHECK(LayersInFront() > 3 * PanelHeight);
	CHECK(Run.Brightness() > 0.3);
}
