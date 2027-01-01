#include "Shell/GameRun.h"

#include "Shell/PlayersGames.h"
#include "Support/MadeUpProgram.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

using namespace Carrotus;

namespace
{
	/** The games of this computer in a program, with folders of their own. */
	struct FTrial
	{
		explicit FTrial(const std::string& Name) : Scratch(Name) {}

		Tests::FScratchFolder Scratch;
		Tests::FMadeUpProgram Program;
		FPlayersGames Games{Program, CARROTUS_GAMES_DIR};
		FGameRun Run{Program, Games, Scratch.Path / "Saves", Scratch.Path};
	};
}

TEST_CASE("Without a game nothing runs, and the reason is told", "[Shell][Run]")
{
	FTrial Trial("NoGame");
	CHECK_FALSE(Trial.Run.Begin());
	CHECK_FALSE(Trial.Run.IsRunning());
	CHECK_FALSE(Trial.Run.Problem().empty());
	CHECK(Trial.Program.WasTold(ETold::Trouble));
	CHECK(Trial.Program.Heard == nullptr);
}

TEST_CASE("A game that runs goes on by the clock, is seen and heard, and is played again the next time", "[Shell][Run]")
{
	FTrial Trial("OneGame");
	if (!Trial.Games.Refresh() || Trial.Games.Library().Find(EEdition::Jazz1) == nullptr)
	{
		SKIP("the first game was not found");
	}
	FGameRun& Run = Trial.Run;
	REQUIRE(Run.Begin(*StartInLevel("0,0")));
	CHECK(Trial.Program.Heard == Run.Playing());
	CHECK(Trial.Program.Chosen.LastEdition == EditionOf(EEdition::Jazz1).Key);
	const uint32 Opening = Run.Show({1280, 720}).SheetNumber;
	CHECK(Run.Advance(2.0) == FGameRun::EOutcome::GoesOn);
	const FFrameShown Shown = Run.Show({1280, 720});
	const uint32 Sheet = Shown.SheetNumber;
	CHECK(Sheet != Opening);
	CHECK(Shown.Latest.Width * Run.Playing()->Scale().X >= 1280);
	CHECK(Shown.Alpha >= 0.0);
	CHECK(Shown.Alpha <= 1.0);
	CHECK(Run.Advance(1.0) == FGameRun::EOutcome::GoesOn);
	CHECK(Run.Show({1280, 720}).SheetNumber == Sheet);
	Run.End();
	CHECK_FALSE(Run.IsRunning());
	CHECK(Trial.Program.Heard == nullptr);

	// Its pictures are others than those of the game before, whatever each game counts itself.
	REQUIRE(Run.Begin());
	CHECK(Run.Show({1280, 720}).SheetNumber > Sheet);
}

TEST_CASE("A held game waits, and goes on without the time that has passed", "[Shell][Run]")
{
	FTrial Trial("HeldGame");
	if (!Trial.Games.Refresh() || Trial.Games.Library().Find(EEdition::Jazz1) == nullptr)
	{
		SKIP("the first game was not found");
	}
	REQUIRE(Trial.Run.Begin(*StartInLevel("0,0")));
	CHECK(Trial.Run.KeepUp(true) == FGameRun::EOutcome::GoesOn);
	const double Alpha = Trial.Run.Show({640, 400}).Alpha;
	CHECK(Trial.Run.KeepUp(true) == FGameRun::EOutcome::GoesOn);
	CHECK(Trial.Run.Show({640, 400}).Alpha == Alpha);
	CHECK(Trial.Run.KeepUp(false) == FGameRun::EOutcome::GoesOn);
}

TEST_CASE("A game whose files are gone since it was found does not begin, and the reason is told", "[Shell][Run]")
{
	const FInstalledEdition* const Player = Tests::PlayerGames().Find(EEdition::HolidayHare95);
	if (Player == nullptr)
	{
		SKIP("Holiday Hare 95 was not found");
	}
	const Tests::FScratchFolder Scratch("GoneGame");
	const std::filesystem::path Folder = Scratch.Path / "Games";
	std::filesystem::create_directories(Folder);
	std::filesystem::copy_file(Player->Program, Folder / "JAZZ.EXE");
	const FGameFolder From(Player->Folder());
	for (const std::string_view File : EditionOf(EEdition::HolidayHare95).Files)
	{
		std::filesystem::copy_file(From.Find(File), Folder / From.Find(File).filename());
	}
	Tests::FMadeUpProgram Program;
	FPlayersGames Games(Program, Folder);
	REQUIRE(Games.Refresh());
	REQUIRE(Games.Library().Find(EEdition::HolidayHare95)->Folder() == Folder);
	std::filesystem::remove_all(Folder);

	FGameRun Run(Program, Games, Scratch.Path / "Saves", Scratch.Path);
	FGameStart Start;
	Start.Edition = EEdition::HolidayHare95;
	CHECK_FALSE(Run.Begin(Start));
	CHECK_FALSE(Run.IsRunning());
	CHECK(Run.Problem().find("could not be read") != std::string::npos);
	CHECK(Program.WasTold(ETold::Trouble));
	CHECK(Program.Heard == nullptr);
	CHECK(Program.Chosen.LastEdition.empty());
}
