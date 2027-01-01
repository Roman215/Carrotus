#include "Jazz1/Formats/Recording.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Play/Cheats.h"
#include "Jazz1/Shell/Shell.h"
#include "Support/FirstShell.h"
#include "Support/Jazz1Game.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <thread>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

TEST_CASE("The first game leads from its start through the menus into a level and back", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	CHECK_FALSE(ShowsLevel(Run));
	CHECK_FALSE(Run.Game->IsPlaying());
	CHECK(Run.Brightness() > 0.9);

	BeginNewGame(Run);
	CHECK(ShowsLevel(Run));
	CHECK(Run.Game->Previous() != nullptr);

	// The menu in play, where nothing moves, and its last line.
	Run.Tap("Escape", WindowOpens);
	CHECK_FALSE(Run.Game->IsPlaying());
	CHECK(ShowsLevel(Run));
	CHECK(Run.Game->Previous() == nullptr);
	Run.Tap("Up");
	Run.Tap("Enter", 200);
	CHECK_FALSE(ShowsLevel(Run));

	// Out of the game, past its last pictures.
	Run.Tap("Escape", 100);
	CHECK(WaitFor(Run,
		[&]
		{
			Run.Tap("SpaceBar", 20);
			return Run.Game->IsOver();
		}));
	CHECK_FALSE(Run.Game->Failure());
	CHECK(Host.Changes == 0);
	// The levels the player has seen, and nothing else.
	CHECK(Host.Files.size() == 1);
	CHECK(Host.Files.contains("Stages.txt"));
}

TEST_CASE("A game saved in play goes on from there, from the main menu and in play", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{4, 1, Jazz1::EDifficulty::Hard});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(100);
	Run.Tap("F6", WindowOpens);
	Run.Tap("Down");
	Run.Tap("Enter");
	Run.Type("Hole 2");
	Run.Step(20);
	Run.Tap("Enter", 50);
	REQUIRE(Host.Files.contains("SAVE.1"));
	const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(Host.Files.at("SAVE.1"));
	REQUIRE(Saved);
	CHECK(Saved.Value().Name.starts_with("HOLE 2"));
	CHECK(Saved.Value().World == 4);
	CHECK(Saved.Value().Level == 1);
	CHECK(Saved.Value().Difficulty == Jazz1::EDifficulty::Hard);
	CHECK(Run.Game->IsPlaying());

	// Where nothing can be written, the game says so and goes on after a key.
	Host.bKeeps = false;
	Run.Tap("F6", WindowOpens);
	Run.GoToSlot(0);
	Run.Tap("Enter");
	Run.Type("Lost");
	Run.Step(20);
	Run.Tap("Enter", 200);
	CHECK_FALSE(Run.Game->IsPlaying());
	Run.Tap("SpaceBar");
	CHECK(Run.Game->IsPlaying());
	CHECK_FALSE(Host.Files.contains("SAVE.0"));

	const uint32 Sheet = Run.Game->SheetNumber();
	Run.Tap("F5", WindowOpens);
	Run.Tap("Enter");
	CHECK(WaitFor(Run, [&] { return Run.Game->IsPlaying() && Run.Game->SheetNumber() == Sheet + 2; }));

	Tests::FShellRun Later = Open(EEdition::Jazz1, Host);
	GoToMenu(Later);
	Later.Tap("Down", 20);
	Later.Tap("Enter", 60);
	Later.Tap("Enter");
	CHECK(WaitFor(Later, [&] { return Later.Game->IsPlaying(); }));
	Later.Step(100);
	// The same level on the same day: what it shows is the same.
	CHECK(Later.Game->Sheet().Height() == Run.Game->Sheet().Height());
}

TEST_CASE("Words typed in a pause do what they do in the original", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);

	SECTION("A level can be left for the next")
	{
		const uint32 Sheet = Run.Game->SheetNumber();
		TypeCheat(Run, Folder, Jazz1::ECheat::SkipLevel);
		CHECK(WaitFor(Run, [&] { return Run.Game->IsPlaying() && Run.Game->SheetNumber() == Sheet + 2; }));
	}
	SECTION("No bonus stage follows a level that is left by a cheat")
	{
		TypeCheat(Run, Folder, Jazz1::ECheat::BonusStage);
		Run.Step(30);
		TypeCheat(Run, Folder, Jazz1::ECheat::SkipLevel);
		REQUIRE(WaitFor(Run, [&] { return !ShowsLevel(Run); }));
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		CHECK(ShowsLevel(Run));
	}
	SECTION("The greetings are shown over the level until a key is pressed")
	{
		TypeCheat(Run, Folder, Jazz1::ECheat::Greetings);
		CHECK_FALSE(Run.Game->IsPlaying());
		CHECK(ShowsLevel(Run));
		Run.Step(WindowOpens);
		Run.Tap("Enter", 20);
		CHECK(Run.Game->IsPlaying());
	}
	SECTION("The program ends at once")
	{
		TypeCheat(Run, Folder, Jazz1::ECheat::Leave);
		CHECK(Run.Game->IsOver());
	}
	SECTION("Without Backspace a pause ends at the first key")
	{
		const int32 Steps = Run.StepsDone();
		Run.Tap("P");
		CHECK(Run.Game->Previous() == nullptr);
		Run.Tap("Q");
		CHECK(Run.Game->Previous() != nullptr);
		CHECK(Run.StepsDone() > Steps);
	}
}

TEST_CASE("Holiday Hare 95 leads from its start through the menus into its first level", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::HolidayHare95, Host);
	GoToMenu(Run);
	BeginNewGame(Run);
	CHECK(ShowsLevel(Run));

	Run.Tap("F6", WindowOpens);
	Run.Tap("Enter");
	Run.Type("Snow");
	Run.Step(20);
	Run.Tap("Enter", 100);
	REQUIRE(Host.Files.contains("SAVE.0"));
	const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(Host.Files.at("SAVE.0"));
	REQUIRE(Saved);
	CHECK(Saved->World == 50);
	CHECK(Saved->Level == 0);
}

TEST_CASE("Left alone, the menu shows the recorded games and the high scores, until a key is pressed", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	constexpr int32 LongestRecording = 6000;
	// The first is of a bonus stage.
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	CHECK_FALSE(ShowsLevel(Run));
	CHECK(WaitFor(Run, [&] { return !Run.Game->IsPlaying(); }, LongestRecording));
	REQUIRE(WaitFor(Run, [&] { return ShowsLevel(Run); }));
	Run.Step(100);
	Run.Tap("Q", 60);
	CHECK_FALSE(ShowsLevel(Run));
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("The recorded games go the same way in a wide window", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Narrow = Open(EEdition::Jazz1, Host);
	Tests::FShellRun Wide = Open(EEdition::Jazz1, Host);
	Wide.Game->SetArea({Jazz1::MostViewWidth, 200});
	GoToMenu(Narrow);
	GoToMenu(Wide);
	// The stage, the scores, and two of the levels.
	int32 StepsOfLevels = 0;
	for (int32 Step = 0; Step < 25000; ++Step)
	{
		Narrow.Step();
		Wide.Step();
		REQUIRE(ShowsLevel(Narrow) == ShowsLevel(Wide));
		if (ShowsLevel(Narrow) && Narrow.Game->IsPlaying())
		{
			++StepsOfLevels;
			REQUIRE(Narrow.CameraHeights() == Wide.CameraHeights());
		}
	}
	CHECK(StepsOfLevels > 6000);
}

TEST_CASE("Nobody dies in the recorded games, which last to their ends", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (int32 Number = 1; Number <= Jazz1::FRecording::Count; ++Number)
	{
		INFO("recording " << Number);
		TResult<Jazz1::FRecording> Recording = Jazz1::ReadRecording(Folder.Read(Jazz1::RecordingFile(Number)).Value());
		REQUIRE(Recording);
		if (Recording.Value().IsBonusStage())
		{
			CHECK(Number == 1);
			continue;
		}
		TResult<Jazz1::FPlayWorld> World = Jazz1::LoadPlayWorld(Folder, Game.Tables, Recording.Value().World, Recording.Value().Level);
		REQUIRE(World);
		World.Value().Demo = std::move(Recording.Value().Keys);
		const auto State = std::make_unique<Jazz1::FPlayState>();
		const auto Output = std::make_unique<Jazz1::FPlayOutput>();
		Jazz1::StartGame(*State, Jazz1::EDifficulty::Medium, Game.Tables.BlastAnimation);
		Jazz1::StartLevel(World.Value(), *State);
		int32 Steps = 0;
		constexpr int32 MostSteps = 6000;
		while (Steps < MostSteps && !Jazz1::IsPlayOver(*State))
		{
			Jazz1::StepPlay(World.Value(), *State, {}, *Output);
			++Steps;
			REQUIRE(State->Player.Dying == 0);
		}
		CHECK(Steps < MostSteps);
		CHECK(State->DemoPlace == -1);
		CHECK(State->Player.Score > 0);
	}
}

TEST_CASE("The window can change its shape on every screen of the first game", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	constexpr std::array<int32, 6> Widths{320, 428, 748, 1068, 400, 1200};
	bool bSame = true;
	int32 Changes = 0;
	Run.Play("100:Escape 200:Down 220:Down 240:Down 260:Enter 330:Enter 430:Escape 460:Down 480:Down 500:Enter 540:Escape 560:Escape "
			 "600:Up 620:Up 640:Up 660:Enter 710:Enter 780:Enter 860:Enter 1540:+Right 1700:-Right 1720:Escape 1800:Escape 1840:P 1900:P 1940:F6 "
			 "2000:Escape 2040:Escape 2100:Up 2120:Enter",
		2400, 11,
		[&](int32)
		{
			const int32 Width = Widths[static_cast<std::size_t>(Changes++) % Widths.size()];
			Run.Game->SetArea({Width, 200});
			Run.Step();
			Run.Game->Prepare(0.5);
			bSame = bSame && Run.Game->Latest().Width == Width && Run.Picture().Width == Width;
		});
	CHECK(bSame);
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("A wider view of a level begins with the next step, and with nothing to move on from", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(10);
	const uint32 Sheet = Run.Game->SheetNumber();
	CHECK(Run.Game->Latest().Width == 320);
	CHECK(Run.Game->Previous() != nullptr);
	Run.Game->SetArea({854, 200});
	Run.Step();
	CHECK(Run.Game->Latest().Width == 854);
	CHECK(Run.Game->Previous() == nullptr);
	Run.Step();
	CHECK(Run.Game->Previous() != nullptr);
	CHECK(Run.Game->SheetNumber() == Sheet);
}

TEST_CASE("The second game's camera shows a level from further away, and nothing else", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	constexpr FDisplaySize Area{2560, 1440};
	Tests::FMadeUpHost UsualHost;
	Tests::FShellRun Usual = Open(EEdition::Jazz1, UsualHost, Jazz1::FStartAt{});
	Tests::FMadeUpHost Host;
	Host.Chosen.Display.FirstCamera = ELike::SecondGame;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	for (Tests::FShellRun* Game : {&Usual, &Run})
	{
		Game->Game->SetArea(Area);
		REQUIRE(WaitFor(*Game, [&] { return Game->Game->IsPlaying(); }));
		Game->Step(100);
	}
	CHECK(Run.Game->Latest().Width == 854);
	CHECK(Run.Game->Latest().Height == 480);
	CHECK(Run.Game->Scale() == FPixelScale{3, 3});

	// The panel is as large as ever, at the lower edge.
	const FColourRaster Near = Usual.OnDisplay();
	const FColourRaster Far = Run.OnDisplay();
	const FPixelScale Hud = Usual.Game->Scale();
	const FBox Panel{0, 0, Jazz1::PictureWidth * Hud.X, 33 * Hud.Y};
	const auto Row = [&](const FColourRaster& Seen, int32 Y) {
		const auto First = Seen.Pixels.begin() + static_cast<std::ptrdiff_t>(Seen.Height - Panel.Height + Y) * Seen.Width + (Seen.Width - Panel.Width) / 2;
		return std::vector<FColour>(First, First + Panel.Width);
	};
	bool bSamePanel = true;
	for (int32 Y = 0; Y < Panel.Height; ++Y)
	{
		bSamePanel = bSamePanel && Row(Near, Y) == Row(Far, Y);
	}
	CHECK(bSamePanel);

	// It changes at once, in a pause too.
	Run.Tap("Escape", 60);
	CHECK_FALSE(Run.Game->IsPlaying());
	CHECK(Run.Game->Latest().Width == 854);
	Host.Chosen.Display.FirstCamera = ELike::FirstGame;
	Run.Step();
	CHECK(Run.Game->Latest().Height == 200);
	CHECK(Run.Game->Previous() == nullptr);
	Host.Chosen.Display.FirstCamera = ELike::SecondGame;
	Run.Step();
	CHECK(Run.Game->Latest().Height == 480);
	Run.Tap("Escape", 60);
	CHECK(Run.Game->IsPlaying());
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("Slow motion halves the pace of play and of nothing else", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);
	CHECK(Run.Game->Rate() == VgaRate);
	Run.Tap("T");
	CHECK(Run.Game->Rate() == FStepRate{VgaRate.Steps, 2 * VgaRate.Seconds});
	Run.Tap("Escape", WindowOpens);
	CHECK(Run.Game->Rate() == VgaRate);
	Run.Tap("Escape");
	CHECK(Run.Game->Rate() != VgaRate);
	Run.Tap("T");
	CHECK(Run.Game->Rate() == VgaRate);
}

TEST_CASE("Out of lives the player is asked, and goes on or comes back to the menus", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	// On the hard way the time runs out for whoever stands still.
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0, Jazz1::EDifficulty::Hard});
	constexpr int32 MostSteps = 200'000;
	const auto LoseAllLives = [&]
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		REQUIRE(WaitFor(Run, [&] { return !ShowsLevel(Run); }, MostSteps));
	};
	LoseAllLives();
	const uint32 Sheet = Run.Game->SheetNumber();
	Run.Step(100);
	Run.Tap("Y");
	LoseAllLives();
	CHECK(Run.Game->SheetNumber() == Sheet);
	Run.Step(100);
	Run.Tap("N", LongWait);
	CHECK_FALSE(ShowsLevel(Run));
	CHECK_FALSE(Run.Game->Failure());
	CHECK_FALSE(Run.Game->IsOver());
}

TEST_CASE("A level that is not there ends the game with a reason", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{99, 0, Jazz1::EDifficulty::Easy});
	Run.Step(100);
	REQUIRE(Run.Game->Failure());
	CHECK(Run.Game->Failure()->Message.find("LEVEL0.099") != std::string::npos);
}

TEST_CASE("Sound can be asked for while the game runs, and is heard", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
	std::atomic<bool> bGoesOn = true;
	std::atomic<int32> Loudest = 0;
	std::atomic<int32> Rounds = 0;
	std::thread Speaker(
		[&]
		{
			std::vector<int16> Sound(2 * 480);
			while (bGoesOn)
			{
				Run.Game->RenderSound(Sound);
				for (const int16 Sample : Sound)
				{
					Loudest = std::max(Loudest.load(), std::abs(int32{Sample}));
				}
				++Rounds;
			}
		});
	// On a busy machine the game would be over before the other thread had its first turn.
	const auto HearSome = [&]
	{
		for (const int32 Before = Rounds; Rounds == Before;)
		{
			std::this_thread::yield();
		}
		return Run.Game->IsPlaying() && Loudest > 1000;
	};
	WaitFor(Run, HearSome, 5 * LongWait);
	Run.Step(150);
	Run.Tap("Escape", WindowOpens);
	Run.Tap("Up");
	Run.Tap("Enter", 300);
	bGoesOn = false;
	Speaker.join();
	CHECK(Loudest > 1000);
	CHECK_FALSE(ShowsLevel(Run));
}
