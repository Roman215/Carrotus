#include "Jazz2/Play/PlayWorld.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <memory>
#include <tuple>

using namespace Carrotus;

namespace
{
	/** From the main page over those of a game together into its first level. */
	void BeginTogether(Tests::FShellRun& Run)
	{
		Tests::GoToMainPage(Run);
		Run.Tap("Enter", 60);
		Run.Tap("Down");
		// More than one play; together; so many; as they were the last time; the episode; how hard.
		for (int32 Page = 0; Page < 6; ++Page)
		{
			CAPTURE(Page);
			REQUIRE_FALSE(Tests::ShowsLevel(Run));
			Run.Tap("Enter", 60);
		}
		Tests::EnterLevel(Run);
	}

	void SetPlayers(Tests::FMadeUpHost& Host, int32 Count)
	{
		Host.Controllers = 2;
		Host.Chosen.SecondGame.PlayerCount = Count;
		constexpr std::array<std::string_view, FSecondGameOptions::MostPlayers> Names{"One", "Two", "Three", "Four"};
		for (std::size_t Player = 0; Player < Names.size(); ++Player)
		{
			Host.Chosen.SecondGame.Players[Player].Name = Names[Player];
		}
	}

	/** The level as it is now, which the player saves to find out. */
	std::shared_ptr<const Jazz2::FPlayState> PlayNow(Tests::FShellRun& Run, const Tests::FMadeUpHost& Host)
	{
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Tap("Enter", 5);
		REQUIRE(Host.Files.contains("SAVEGAME.000"));
		const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.000")->second);
		REQUIRE(Saved);
		REQUIRE(Saved.Value().Play);
		return Saved.Value().Play;
	}
}

TEST_CASE("Four at one machine each play with their own controls and see their own part of the level", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	SetPlayers(Host, 4);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	BeginTogether(Run);
	Run.Step(100);
	const FFrame& Frame = Run.Game->Latest();
	CHECK(Frame.Views.size() == 4);
	for (const FFrameView& View : Frame.Views)
	{
		CAPTURE(View.Window.X, View.Window.Y);
		CHECK(View.Window.Width == Frame.Width / 2);
		CHECK(Tests::Brightness(Run, View.Window) > 0.3);
	}

	struct FWay
	{
		std::string_view Left;
		int32 Controller;
	};
	constexpr std::array<FWay, 4> Ways{{{"Left", 0}, {"Gamepad_DPad_Left", 0}, {"Gamepad_DPad_Left", 1}, {"A", 0}}};
	for (std::size_t Moves = 0; Moves < Ways.size(); ++Moves)
	{
		Run.Press(Ways[Moves].Left, Ways[Moves].Controller);
		Run.Step(10);
		Run.Release(Ways[Moves].Left, Ways[Moves].Controller);
		const std::shared_ptr<const Jazz2::FPlayState> Play = PlayNow(Run, Host);
		for (std::size_t Player = 0; Player < Ways.size(); ++Player)
		{
			CAPTURE(Moves, Player);
			CHECK(Play->Players[Player].bPlays);
			CHECK(int32{Play->Players[Player].Direction} == (Player <= Moves ? -1 : 1));
		}
	}

	// Nor do they change them when the game is loaded.
	Run.Tap("F5", 20);
	Run.Tap("Enter");
	Tests::EnterLevel(Run);
	Run.Press("D");
	Run.Step(10);
	const std::shared_ptr<const Jazz2::FPlayState> Play = PlayNow(Run, Host);
	for (std::size_t Player = 0; Player < Ways.size(); ++Player)
	{
		CAPTURE(Player);
		CHECK(int32{Play->Players[Player].Direction} == (Player == 3 ? 1 : -1));
	}
}

TEST_CASE("The players' pages give each what there is, and a button says whose controller it is", "[Jazz2][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr std::string_view Button = "Gamepad_FaceButton_Bottom";
	Tests::FMadeUpHost Host;
	SetPlayers(Host, 2);
	FSecondGameOptions& Options = Host.Chosen.SecondGame;
	Options.bControlsChosen = true;
	Options.Players[0].Controls = ControllerSet(2);
	Options.Players[1].Controls = EControlSet::Keyboard;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	Tests::GoToMainPage(Run);
	Run.Tap("Enter", 60);
	Run.Tap("Down");
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 60);
	const auto ControlsAre = [&Options](EControlSet First, EControlSet Second)
	{ return Options.bControlsChosen && Options.Players[0].Controls == First && Options.Players[1].Controls == Second; };
	// Opened and left again, the page changes nothing, though the first one's controller is not there today.
	Run.Tap("Enter", 60);
	Run.Tap("Escape", 60);
	CHECK(ControlsAre(ControllerSet(2), EControlSet::Keyboard));
	const auto PressForControls = [&](int32 Player, int32 Controller)
	{
		Run.Tap("Enter", 60);
		Run.Tap("Up", 20);
		if (Player == 1)
		{
			Run.Tap("Right", 20);
		}
		// Into the page of a player who has a name: the line below that, and beside it.
		for (const std::string_view Key : {"Enter", "Down", "Right"})
		{
			Run.Tap(Key, 30);
		}
		Run.TapOn(Controller, Button, 30);
		Run.Tap("Escape", 30);
		Run.Tap("Escape", 60);
	};
	PressForControls(1, 1);
	CHECK(ControlsAre(ControllerSet(0), ControllerSet(1)));
	PressForControls(0, 1);
	CHECK(ControlsAre(ControllerSet(1), ControllerSet(0)));
}

TEST_CASE("A level's picture for the stage select is taken from views smaller than it, too", "[Jazz2][Party][Stages][Camera]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const auto [Width, Height, Players] = GENERATE(std::tuple{5120, 1440, 3}, std::tuple{640, 400, 2}, std::tuple{640, 400, 4});
	CAPTURE(Width, Height, Players);
	Tests::FMadeUpHost Host;
	Host.Chosen.Display.SecondCamera = ELike::FirstGame;
	SetPlayers(Host, Players);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{}, {Width, Height});
	BeginTogether(Run);
	const auto IsView = [](const auto& File) { return File.first.ends_with(".view"); };
	CHECK(std::ranges::count_if(Host.Files, IsView) == 1);
}

TEST_CASE("A player's colours change places with every rabbit but the first game's Jazz", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr uint32 Colours = 0x10203040;
	constexpr uint32 Swapped = 0x20104030;
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1)};
	SetPlayers(Host, 2);
	const FLocalPlayer& Player = Host.Chosen.SecondGame.Players[0];
	Host.Chosen.SecondGame.Players[0].Colours = Colours;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	Tests::GoToMainPage(Run);
	// More than one play; together.
	Run.Tap("Enter", 60);
	Run.Tap("Down");
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 60);
	constexpr std::array<std::pair<int32, uint32>, 4> Turns{{{1, Swapped}, {2, Colours}, {FLocalPlayer::FirstJazz, Colours}, {0, Swapped}}};
	for (const auto& [Rabbit, Expected] : Turns)
	{
		// So many; the first player's page; the line below the name; back out to where what was chosen is kept.
		for (const std::string_view Key : {"Enter", "Up", "Enter", "Down", "Enter", "Escape", "Escape"})
		{
			Run.Tap(Key, 30);
		}
		CAPTURE(Rabbit);
		CHECK(Player.Rabbit == Rabbit);
		CHECK(Player.Colours == Expected);
	}
}

TEST_CASE("On a wide screen two stand side by side, on others as the level has it, and three where it is as wide as three", "[Jazz2]")
{
	const auto World = std::make_unique<Jazz2::FPlayWorld>();
	const auto IsGrid = [&](int32 Across, int32 Down) { return World->Views().Across == Across && World->Views().Down == Down; };
	World->ScreenWidth = 1280;
	World->ScreenHeight = 480;
	CHECK(IsGrid(1, 1));
	World->PlayerCount = 2;
	CHECK(IsGrid(2, 1));
	World->ScreenWidth = 854;
	CHECK(IsGrid(1, 2));
	World->Level.bSplitsUpright = true;
	CHECK(IsGrid(2, 1));
	World->PlayerCount = 3;
	CHECK(IsGrid(2, 2));
	World->ScreenWidth = 1280;
	CHECK(IsGrid(2, 2));
	World->ScreenWidth = 1706;
	CHECK(IsGrid(3, 1));
	World->PlayerCount = 4;
	CHECK(IsGrid(2, 2));

	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const int32 Players = GENERATE(2, 3);
	CAPTURE(Players);
	Tests::FMadeUpHost Host;
	SetPlayers(Host, Players);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{}, {1706, 480});
	BeginTogether(Run);
	Run.Step(100);
	const FFrame& Frame = Run.Game->Latest();
	REQUIRE(Frame.Views.size() == static_cast<std::size_t>(Players));
	for (const FFrameView& View : Frame.Views)
	{
		CHECK(View.Window.Height == Frame.Height);
		CHECK(View.Window.Width >= Frame.Width / Players - 2);
		CHECK(Tests::Brightness(Run, View.Window) > 0.3);
	}
}
