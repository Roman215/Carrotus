#include "Guests/OtherSaves.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Support/Jazz2Shell.h"
#include "Support/VisitRun.h"

#include <algorithm>
#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	/** Longer than the way to another planet takes. */
	constexpr int32 LongWait = 1500;

	std::vector<uint8> SavedInFirstGame()
	{
		return Jazz1::WriteSavedGame({.Name = "A GAME", .World = 1, .Level = 0}, 1);
	}

	/** Goes to the page of saved games from the first game's main menu. */
	Tests::FShellRun OpenFirstPage(Tests::FMadeUpHost& Host)
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
		Run.Step(60);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		return Run;
	}

	/** The same in the second game. */
	Tests::FShellRun OpenSecondPage(Tests::FMadeUpHost& Host)
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
		Tests::GoToMainPage(Run);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		return Run;
	}

	void CheckGoesTo(const Tests::FMadeUpHost& Host, EEdition Game, EEdition Home)
	{
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == Game);
		CHECK_FALSE(Host.WentTo->bToMenus);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->bGoesOn);
		CHECK(Host.WentTo->Visit->Home == Home);
	}

	void CheckGoesHome(const Tests::FMadeUpHost& Host, EEdition Home)
	{
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == Home);
		CHECK(Host.WentTo->bToMenus);
		CHECK_FALSE(Host.WentTo->Visit);
	}
}

TEST_CASE("Other games are offered where somebody has saved in them", "[Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	const std::vector<EEdition> Before = GamesWithSaves(Host);
	// The player's own copies may have saved games of the originals'.
	REQUIRE(Before.empty());
	Host.FilesOfOthers[EEdition::ChristmasChronicles]["SAVEGAME.004"] = {1};
	CHECK(GamesWithSaves(Host) == std::vector{EEdition::ChristmasChronicles});
	Host.FilesOfOthers[EEdition::HolidayHare95]["SAVE.3"] = {1};
	CHECK(GamesWithSaves(Host) == std::vector{EEdition::HolidayHare95, EEdition::ChristmasChronicles});
	Host.Others.clear();
	CHECK(GamesWithSaves(Host).empty());
}

TEST_CASE("The first game's page of saved games leads to those of the others", "[Jazz1][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	SECTION("There are none, and the fifth line leads back")
	{
		Tests::FShellRun Run = OpenFirstPage(Host);
		Tests::Tap(Run, "Down", 4);
		Run.Tap("Enter", 60);
		CHECK_FALSE(Host.WentTo);
		// Out of the game, for the main menu is there again.
		Run.Tap("Escape", 100);
		CHECK(Tests::WaitFor(Run, [&] { Run.Tap("SpaceBar", 20); return Run.Game->IsOver(); }));
	}
	SECTION("One has some")
	{
		Host.FilesOfOthers[EEdition::Jazz2]["SAVEGAME.000"] = {1};
		Tests::FShellRun Run = OpenFirstPage(Host);
		Tests::Tap(Run, "Down", 4);
		Run.Tap("Enter", 60);
		CheckGoesTo(Host, EEdition::Jazz2, EEdition::Jazz1);
	}
	SECTION("Several have")
	{
		Host.FilesOfOthers[EEdition::Jazz2]["SAVEGAME.000"] = {1};
		Host.FilesOfOthers[EEdition::HolidayHare95]["SAVE.0"] = {1};
		Tests::FShellRun Run = OpenFirstPage(Host);
		Tests::Tap(Run, "Down", 4);
		Run.Tap("Enter", 60);
		CHECK_FALSE(Host.WentTo);
		// Back to the slots, and there again.
		Run.Tap("Escape", 60);
		Run.Tap("Enter", 60);
		CHECK_FALSE(Host.WentTo);
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		CheckGoesTo(Host, GamesWithSaves(Host)[1], EEdition::Jazz1);
	}
}

TEST_CASE("The second game's page of saved games leads to those of the others", "[Jazz2][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.FilesOfOthers[EEdition::Jazz1]["SAVE.0"] = SavedInFirstGame();
	SECTION("One has some")
	{
		Tests::FShellRun Run = OpenSecondPage(Host);
		// The last line but one.
		Tests::Tap(Run, "Up", 2);
		Run.Tap("Enter", 200);
		CheckGoesTo(Host, EEdition::Jazz1, EEdition::Jazz2);
	}
	SECTION("Several have")
	{
		Host.FilesOfOthers[EEdition::ChristmasChronicles]["SAVEGAME.000"] = {1};
		Tests::FShellRun Run = OpenSecondPage(Host);
		Tests::Tap(Run, "Up", 2);
		Run.Tap("Enter", 60);
		Run.Tap("Escape", 60);
		CHECK_FALSE(Host.WentTo);
		Run.Tap("Enter", 60);
		Run.Tap("Down");
		Run.Tap("Enter", 200);
		CheckGoesTo(Host, EEdition::ChristmasChronicles, EEdition::Jazz2);
	}
	SECTION("In a level only the own ones are offered")
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F5", 60);
		// From the first slot up to the last line, and up again to the last slot, which is empty.
		Tests::Tap(Run, "Up", 2);
		Run.Tap("Enter", 60);
		CHECK_FALSE(Host.WentTo);
		CHECK_FALSE(Run.Game->IsPlaying());
		Run.Tap("Down");
		Run.Tap("Enter", 60);
		CHECK(Run.Game->IsPlaying());
	}
}

TEST_CASE("Somebody from the second game goes on in the first with what was saved there, and comes back", "[Jazz1][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Files["SAVE.0"] = SavedInFirstGame();
	// Were this page to offer other games, the visit would lead on from one to the next.
	Host.FilesOfOthers[EEdition::HolidayHare95]["SAVE.0"] = SavedInFirstGame();
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{.Home = EEdition::Jazz2, .bGoesOn = true}});
	Run.Step(120);
	CHECK(Run.Brightness() > 0.5);
	SECTION("They take one")
	{
		Run.Tap("Enter");
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		Run.Step(100);
		Run.Tap("Escape", 40);
		Run.Tap("Up");
		Run.Tap("Enter");
	}
	SECTION("They take none")
	{
		Tests::Tap(Run, "Down", 4);
		Run.Tap("Enter");
	}
	REQUIRE(Tests::WaitFor(Run, [&] { return Host.WentTo.has_value(); }, 400));
	CheckGoesHome(Host, EEdition::Jazz2);
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("Somebody from the first game goes on in the second with what was saved there, and comes back", "[Jazz2][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	{
		Tests::FShellRun Before = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {EVisitor::FirstJazz}}});
		Tests::EnterLevel(Before);
		Before.Step(60);
		Before.Tap("F6", 60);
		Before.Tap("Enter");
		Before.Tap("Enter", 60);
		REQUIRE(Host.Files.contains("SAVEGAME.000"));
	}
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{.Home = EEdition::Jazz1, .bGoesOn = true}});
	Run.Step(60);
	SECTION("They take one")
	{
		Run.Tap("Enter");
		Tests::EnterLevel(Run);
		Run.Step(20);
		// The panel that the first game has at home stands below the level.
		const FFrame& Seen = Run.Game->Latest();
		REQUIRE(Seen.Views.size() == 1);
		CHECK(Seen.Views.front().Window.Height < Seen.Height);
		Run.Tap("Escape", 40);
		Run.Tap("Up", 20);
		Run.Tap("Enter", 20);
		Run.Tap("Y", 20);
	}
	SECTION("They take none")
	{
		Run.Tap("Escape");
	}
	REQUIRE(Tests::WaitFor(Run, [&] { return Host.WentTo.has_value(); }, 400));
	CheckGoesHome(Host, EEdition::Jazz1);
	CHECK_FALSE(Run.Game->Failure());
}
