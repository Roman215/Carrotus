#include "Guests/OtherEpisodes.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;

namespace
{
	/** Longer than the way to another planet takes. */
	constexpr int32 LongWait = 1500;

	std::vector<uint8> BytesOf(std::string_view Text)
	{
		return {Text.begin(), Text.end()};
	}
}

TEST_CASE("The other games' episodes are read with their names and pictures", "[Jazz1][Jazz2][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::HolidayHare95);
	Host.FilesOfOthers[EEdition::Jazz2]["Episodes.txt"] = BytesOf("prince.j2e\n");
	const std::vector<FOtherEpisode> Episodes = ReadOtherEpisodes(Host);
	// Eleven of the first game, six of the second, one for Christmas: none that only leads to other levels.
	REQUIRE(Episodes.size() == 18);
	CHECK(Episodes[0].Name == "Turtle Terror");
	CHECK(Episodes[0].Key == "0");
	CHECK(Episodes[10].Name == "Bonus Levels");
	CHECK(Episodes[12].Name == "Formerly a Prince");
	CHECK(Episodes[12].Key == "prince.j2e");
	CHECK(Episodes[17].Game == EEdition::ChristmasChronicles);
	for (const FOtherEpisode& Episode : Episodes)
	{
		INFO(Episode.Name);
		CHECK(Episode.Picture.Pixels.size() == static_cast<std::size_t>(Episode.Picture.Width) * static_cast<std::size_t>(Episode.Picture.Height));
		CHECK(Episode.Picture.Width > 100);
		// The first two stand open, one was finished, and so the next is open too.
		CHECK(Episode.bIsLocked == (Episode.Name == "Flashback" || Episode.Name == "Funky Monkeys"));
	}

	Host.Others.clear();
	CHECK(ReadOtherEpisodes(Host).empty());
}

TEST_CASE("The first game's menus lead to an episode of the second", "[Jazz1][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	std::erase(Host.Others, EEdition::HolidayHare95);
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
	// Past the start it is the menu that comes first.
	Run.Step(60);
	CHECK(Run.Brightness() > 0.9);
	Run.Tap("Enter", 60);
	Tests::Tap(Run, "Down", 2);
	Run.Tap("Enter", 100);
	// The page takes no key while its picture still turns.
	Run.Tap("Down", 150);
	Run.Tap("Enter", 200);
	Run.Tap("O", 200);
	CHECK_FALSE(Host.WentTo);
	Run.Tap("Enter", 200);

	SECTION("One that can be played")
	{
		Run.Tap("Down", 200);
		Run.Tap("Enter", 100);
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == EEdition::Jazz2);
		CHECK_FALSE(Host.WentTo->bToMenus);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->Home == EEdition::Jazz1);
		CHECK(Host.WentTo->Visit->Episode == "prince.j2e");
		CHECK(Host.WentTo->Visit->Difficulty == 2);
		CHECK(Host.WentTo->Visit->Who == std::vector<FVisitor>{EVisitor::Spaz});
	}
	SECTION("One that has to wait")
	{
		Tests::Tap(Run, "Down", 2, 200);
		Run.Tap("Enter", 100);
		CHECK_FALSE(Host.WentTo);
		// The message goes away, and the page is still there.
		Run.Tap("Enter", 100);
		Tests::Tap(Run, "Up", 2, 200);
		Run.Tap("Enter", 100);
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Visit->Episode == "secretf.j2e");
	}
	SECTION("Back to the own ones")
	{
		Run.Tap("Escape", 200);
		Run.Tap("Enter");
		CHECK(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		CHECK_FALSE(Host.WentTo);
	}
}

TEST_CASE("The second game's menus lead to an episode of the first", "[Jazz2][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Chosen.SecondGame.Players[0].Name = "One";
	Host.Chosen.SecondGame.Players[1].Name = "Two";
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
	Tests::GoToMainPage(Run);
	Run.Tap("Enter", 40);
	SECTION("Alone")
	{
		Run.Tap("Enter", 80);
		// The last line, and there the fourth of the first game's.
		Run.Tap("Up", 80);
		Run.Tap("Enter", 80);
		Tests::Tap(Run, "Down", 3, 20);
		Run.Tap("Enter", 80);
		CHECK_FALSE(Host.WentTo);
		Tests::Tap(Run, "Right", 2, 40);
		Run.Tap("Enter", 80);
		Run.Tap("Up", 40);
		Run.Tap("Enter", 200);
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == EEdition::Jazz1);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->Home == EEdition::Jazz2);
		CHECK(Host.WentTo->Visit->Episode == "3");
		CHECK(Host.WentTo->Visit->Difficulty == 0);
		CHECK(Host.WentTo->Visit->Who == std::vector<FVisitor>{EVisitor::Lori});
	}
	SECTION("Several")
	{
		Run.Tap("Down", 20);
		// More than one play; together; two of them; as they were the last time.
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 80);
		// The last line, and there the first of the first game's.
		Run.Tap("Up", 80);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 80);
		Run.Tap("Enter", 200);
		REQUIRE(Host.WentTo);
		REQUIRE(Host.WentTo->Visit);
		CHECK(Host.WentTo->Visit->Episode == "0");
		CHECK(Host.WentTo->Visit->Who == std::vector<FVisitor>{EVisitor::SecondJazz, EVisitor::Spaz});
	}
}

TEST_CASE("Several visit either game together", "[Jazz1][Jazz2][Shell][Visit][Party]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const std::vector<FVisitor> Who{EVisitor::Lori, EVisitor::FirstJazz};
	SECTION("The first")
	{
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "1", 1, Who}});
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		Run.Step(100);
		CHECK(Run.Game->Latest().Colours.size() > 4);
		CHECK_FALSE(Run.Game->Failure());
	}
	SECTION("The second")
	{
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, Who}});
		Tests::EnterLevel(Run);
		Run.Step(60);
		CHECK(Run.Game->Latest().Views.size() == 2);
		CHECK_FALSE(Run.Game->Failure());
	}
}

TEST_CASE("Who visits the first game plays there and comes back to the menus they came from", "[Jazz1][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Chosen.Finished = {GENERATE(true, false), true};
	const bool bHasStyle = Host.Chosen.Finished.AreAll();
	CAPTURE(bHasStyle);
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "1", 1, {EVisitor::Lori}}});
	REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
	Run.Step(100);
	CHECK(Host.Changes == 0);

	// The menu in play has the options third from its end; there the display's fifth line is the HUD, which is the second game's as at home until one is chosen for this game.
	Run.Tap("Escape", 40);
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 60);
	Tests::Tap(Run, "Down", 4);
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen.Display.FirstHud == EHud::FirstGame);
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen.Display.FirstHud == EHud::SecondGame);
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen.Display.FirstHud == EHud::Automatic);
	CHECK(Host.Chosen.Display.SecondHud == EHud::Automatic);
	// The camera is the visit's own.
	Run.Tap("Up");
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen.Display.FirstCamera == ELike::FirstGame);
	Run.Tap("Escape", 30);
	// The style is the home's as well, once it can be chosen.
	Tests::Tap(Run, "Down", 3);
	Run.Tap("Enter", 20);
	FPlayStyles OfHome = bHasStyle ? FPlayStyles{.InSecondGame = EPlayStyle::FirstGame} : FPlayStyles{};
	CHECK(Host.Chosen.Styles == OfHome);
	if (bHasStyle)
	{
		// So are its weapons, of which the toaster is the first here.
		Run.Tap("Down");
		Run.Tap("Enter", 40);
		Run.Tap("Down");
		Run.Tap("Enter", 20);
		OfHome.EndlessInSecondGame.Turn(EArm::Toaster);
		CHECK(Host.Chosen.Styles == OfHome);
		Run.Tap("Escape", 30);
	}
	Run.Tap("Escape", 60);
	REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, 200));

	Run.Tap("Escape", 40);
	Run.Tap("Up");
	Run.Tap("Enter");
	REQUIRE(Tests::WaitFor(Run, [&] { return Host.WentTo.has_value(); }, 400));
	CHECK(Host.WentTo->Game == EEdition::Jazz2);
	CHECK(Host.WentTo->bToMenus);
	CHECK_FALSE(Host.WentTo->Visit);
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("A visitor has the HUD of their home, unless one is chosen for the game they visit", "[Jazz1][Jazz2][Shell][Visit][Hud]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	struct FWay
	{
		EHud InFirst;
		EHud InSecond;
		/** Whose is seen by who comes from the first game to the second, and the other way round. */
		ELike FromFirst;
		ELike FromSecond;
	};
	const FWay Way = GENERATE(FWay{EHud::Automatic, EHud::Automatic, ELike::FirstGame, ELike::SecondGame},
		FWay{EHud::SecondGame, EHud::Automatic, ELike::SecondGame, ELike::SecondGame},
		FWay{EHud::Automatic, EHud::FirstGame, ELike::FirstGame, ELike::FirstGame},
		FWay{EHud::FirstGame, EHud::SecondGame, ELike::SecondGame, ELike::FirstGame});
	CAPTURE(Way.InFirst, Way.InSecond);
	const auto Choose = [&Way](Tests::FMadeUpHost& Host)
	{
		Host.Chosen.Display.FirstHud = Way.InFirst;
		Host.Chosen.Display.SecondHud = Way.InSecond;
	};
	{
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
		Choose(Host);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {EVisitor::FirstJazz}}});
		Tests::EnterLevel(Run);
		Run.Step(60);
		// The panel keeps the level's things clear of the rows it stands on.
		const std::vector<FFrameLayer>& Layers = Run.Game->Latest().Layers;
		const bool bHasPanel = std::ranges::any_of(Layers, [](const FFrameLayer& Layer) { return Layer.HasOwnScale(); });
		CHECK(bHasPanel == (Way.FromFirst == ELike::FirstGame));
	}
	{
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
		Choose(Host);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "1", 1, {EVisitor::FirstJazz}}});
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		Run.Step(60);
		// The signs come with colours of their own.
		CHECK((Run.Game->Latest().Colours.size() > 1) == (Way.FromSecond == ELike::SecondGame));
	}
}

TEST_CASE("Who comes from the second game brings its camera along, and who comes from the first can turn it for the visit", "[Jazz1][Jazz2][Shell][Visit][Camera]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	for (const ELike AtHome : {ELike::FirstGame, ELike::SecondGame})
	{
		Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
		Host.Chosen.Display.SecondCamera = AtHome;
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "1", 1, {EVisitor::Lori}}});
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		CHECK(Run.Game->Latest().Height == (AtHome == ELike::FirstGame ? 240 : 480));
	}

	{
		// One that is set for the visited game holds for visitors too.
		Tests::FMadeUpHost Near = Tests::HostOf(EEdition::Jazz2);
		Near.Chosen.Display.SecondCamera = ELike::FirstGame;
		Tests::FShellRun Run = Tests::Enter(Near, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {EVisitor::FirstJazz}}});
		Tests::EnterLevel(Run);
		Run.Step(60);
		CHECK(Run.Game->Latest().Height == 240);
		Tests::FMadeUpHost Far = Tests::HostOf(EEdition::Jazz1);
		Far.Chosen.Display.FirstCamera = ELike::SecondGame;
		Far.Chosen.Display.SecondCamera = ELike::FirstGame;
		Tests::FShellRun Other = Tests::Enter(Far, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "1", 1, {EVisitor::Lori}}});
		REQUIRE(Tests::WaitFor(Other, [&] { return Other.Game->IsPlaying(); }, LongWait));
		CHECK(Other.Game->Latest().Height == 480);
	}

	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Chosen.Display.FirstCamera = ELike::FirstGame;
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {EVisitor::FirstJazz}}});
	Tests::EnterLevel(Run);
	Run.Step(60);
	CHECK(Run.Game->Latest().Height == 480);
	// The menu in play, its options, there the display's page, and on that the camera.
	const FPlayerSettings Before = Host.Chosen;
	Run.Tap("Escape", 40);
	Tests::Tap(Run, "Down", 3, 20);
	Run.Tap("Enter", 60);
	Tests::Tap(Run, "Down", 1, 20);
	Run.Tap("Enter", 60);
	Tests::Tap(Run, "Down", 3, 20);
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen == Before);
	Run.Tap("Escape", 60);
	Run.Tap("Escape", 60);
	REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, 200));
	Run.Step(2);
	CHECK(Run.Game->Latest().Height == 240);
}

TEST_CASE("Who visits the second game plays there and comes back to the menus they came from", "[Jazz2][Shell][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {EVisitor::FirstJazz}}});
	Tests::EnterLevel(Run);
	Run.Step(60);
	// It looks as at home, and there the first game has its panel below the level.
	const FColourRaster Visited = Tests::Seen(Run);
	const auto AtHome = [](EHud Hud)
	{
		Tests::FMadeUpHost Own = Tests::HostOf(EEdition::Jazz2);
		Own.Chosen.Display.SecondHud = Hud;
		Tests::FShellRun Game = Tests::OpenJazz2(Own, Jazz2::FStartAt{"jung1.j2l", "monk.j2e", 1, Jazz2::Character::FirstJazz});
		Tests::EnterLevel(Game);
		Game.Step(60);
		return Tests::Seen(Game).Pixels;
	};
	const bool bHasPanel = Visited.Pixels == AtHome(EHud::FirstGame);
	const bool bHasSigns = Visited.Pixels == AtHome(EHud::SecondGame);
	CHECK(bHasPanel);
	CHECK_FALSE(bHasSigns);

	// The menu in play: its last line leads to the main menu, once the player has said yes.
	Run.Tap("Escape", 40);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 20);
	Run.Tap("Y", 20);
	Tests::WaitFor(Run, [&] { return Host.WentTo.has_value(); }, 200);
	REQUIRE(Host.WentTo);
	CHECK(Host.WentTo->Game == EEdition::Jazz1);
	CHECK(Host.WentTo->bToMenus);
}
