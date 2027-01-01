#include "Episodes/EpisodeWays.h"
#include "Guests/OtherEpisodes.h"
#include "Support/EpisodeRun.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;

TEST_CASE("An own episode of the first game goes from level to level, and to its end", "[Jazz1][Shell][Episodes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("PlayThree");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;

	SECTION("by its end sign")
	{
		Tests::WriteThree(Files, false);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three")});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		const Jazz1::FSavedGame Saved = Tests::SaveFirst(Run, Host);
		CHECK(Saved.Place.Episode == "Three");
		CHECK(Saved.Place.Level == "two");
		CHECK(Saved.World == Episodes::FirstOwnWorld);
		CHECK(Saved.Level == 1);
	}

	SECTION("and by its secret one")
	{
		Tests::WriteThree(Files, true);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three")});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		CHECK(Tests::SaveFirst(Run, Host).Place.Level == "hidden");
	}

	SECTION("where it is over")
	{
		Tests::WriteThree(Files, false);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three/last")});
		Tests::WaitForLevel(Run);
		CHECK(Tests::ComesHome(Run, Host));
		// It is no level of the game's own to choose again, and has no high scores.
		CHECK_FALSE(Host.Files.contains("Stages.txt"));
	}
}

TEST_CASE("A game saved in an own episode of the first game goes on there", "[Jazz1][Shell][Episodes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("SaveThree");
	Tests::WriteThree(Files, false);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Jazz1::FSavedGame Saved;
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three/two")});
		Tests::WaitForLevel(Run);
		Run.Step(100);
		Run.Play("0:+Right 60:-Right", 100);
		Saved = Tests::SaveFirst(Run, Host);
	}
	const auto GoOn = [&Host]
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
		Run.Step(60);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		return Run;
	};
	const auto XIn = [](const Jazz1::FSavedGame& Game)
	{
		REQUIRE(Game.Moment);
		return Game.Moment->Play->Player.X;
	};

	SECTION("where it was")
	{
		Tests::FShellRun Run = GoOn();
		Tests::WaitForLevel(Run);
		const Jazz1::FSavedGame Now = Tests::SaveFirst(Run, Host);
		CHECK(Now.Place == Saved.Place);
		CHECK(XIn(Now) == XIn(Saved));
		CHECK(XIn(Now) > 0);
	}

	SECTION("at its beginning once the level has been changed")
	{
		Tests::WriteLevel(Files, "Three", "two", "from = \"jazz1/level0.000\"\nbegins = \"as it is\"\nname = \"Changed\"\n");
		Tests::FShellRun Run = GoOn();
		Tests::WaitForLevel(Run);
		const Jazz1::FSavedGame Now = Tests::SaveFirst(Run, Host);
		CHECK(Now.Place.Level == "two");
		CHECK(Now.Place.Sum != Saved.Place.Sum);
		CHECK(XIn(Now) != XIn(Saved));
	}

	SECTION("nowhere where the episode is gone")
	{
		std::filesystem::rename(Files.Path / "Episodes" / "Three", Files.Path / "Episodes" / "Four");
		Tests::FShellRun Run = GoOn();
		CHECK_FALSE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, 400));
		// The menus are still there, and lead to a new game.
		Run.Tap("Escape", 60);
		CHECK(Run.Brightness() > 0.5);
		CHECK_FALSE(Run.Game->IsOver());
	}
}

namespace
{
	/** As above. */
	void WriteThreeOfSecond(const Tests::FScratchFolder& Files, bool bBySecret, std::string_view Episode = Tests::Three)
	{
		constexpr std::string_view Model = "jazz2/castle1.j2l";
		Tests::WriteEpisode(Files, "Three", Episode);
		Tests::WriteLevel(Files, "Three", "one", Tests::LevelAround(Model, bBySecret ? Tests::LevelEndsInSecret : Tests::LevelEnds, "secret = \"hidden\"\nname = \"The first\"\n"));
		Tests::WriteLevel(Files, "Three", "two", "from = \"jazz2/castle1.j2l\"\nbegins = \"as it is\"\n");
		Tests::WriteLevel(Files, "Three", "hidden", "from = \"jazz2/carrot1.j2l\"\nbegins = \"as it is\"\nis secret = \"yes\"\n");
		Tests::WriteLevel(Files, "Three", "last", Tests::LevelAround("jazz2/carrot1.j2l", Tests::LevelEnds));
	}
}

TEST_CASE("An own episode of the second game goes from level to level, and to its end", "[Jazz2][Shell][Episodes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FScratchFolder Files("PlayThreeOfSecond");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	const auto Visit = [](std::string Name) { return FVisit{EEdition::Jazz2, std::move(Name), 1, {EVisitor::SecondJazz}}; };

	SECTION("by its end")
	{
		WriteThreeOfSecond(Files, false);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit("*Three")});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		const Jazz2::FSavedLevel Saved = Tests::SaveSecond(Run, Host);
		CHECK(Saved.Episode == "*Three");
		CHECK(Saved.Level == "*Three/two");
		CHECK(Saved.Title == "two");
		CHECK(Saved.LevelSum != 0);
		CHECK(Saved.LeftLevel.empty());
	}

	SECTION("and by the secret one, from which it comes back")
	{
		WriteThreeOfSecond(Files, true);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit("*Three")});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		const Jazz2::FSavedLevel Saved = Tests::SaveSecond(Run, Host);
		CHECK(Saved.Level == "*Three/hidden");
		CHECK(Saved.LeftLevel == "*Three/one");
		CHECK(Saved.LeftSum != 0);
		CHECK(Saved.LeftSum != Saved.LevelSum);
	}

	SECTION("where it is over")
	{
		WriteThreeOfSecond(Files, false);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit("*Three/last")});
		Tests::WaitForLevel(Run);
		CHECK(Tests::ComesHome(Run, Host));
		CHECK_FALSE(Host.Files.contains("Stages.txt"));
		CHECK_FALSE(Host.Files.contains("Episodes.txt"));
	}
}

TEST_CASE("A game saved in an own episode of the second game goes on there", "[Jazz2][Shell][Episodes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FScratchFolder Files("SaveThreeOfSecond");
	WriteThreeOfSecond(Files, false);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Jazz2::FSavedLevel Saved;
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz2, "*Three/two", 1, {EVisitor::SecondJazz}}});
		Tests::WaitForLevel(Run);
		Run.Play("0:+Right 60:-Right", 100);
		Saved = Tests::SaveSecond(Run, Host);
	}
	REQUIRE(Saved.Play);
	const auto GoOn = [&Host]
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
		Tests::GoToMainPage(Run);
		Run.Tap("Down", 30);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		return Run;
	};
	const auto XIn = [](const Jazz2::FSavedLevel& Game) { return Game.Play->Players[0].X; };

	SECTION("where it was")
	{
		Tests::FShellRun Run = GoOn();
		Tests::WaitForLevel(Run);
		const Jazz2::FSavedLevel Now = Tests::SaveSecond(Run, Host);
		CHECK(Now.Level == Saved.Level);
		CHECK(XIn(Now) == XIn(Saved));
	}

	SECTION("at its beginning once the level has been changed")
	{
		Tests::WriteLevel(Files, "Three", "two", "from = \"jazz2/castle1.j2l\"\nbegins = \"as it is\"\nname = \"Changed\"\n");
		Tests::FShellRun Run = GoOn();
		Tests::WaitForLevel(Run);
		const Jazz2::FSavedLevel Now = Tests::SaveSecond(Run, Host);
		CHECK(Now.Title == "Changed");
		CHECK(XIn(Now) != XIn(Saved));
		CHECK(Now.Players[0].Lives == Saved.Players[0].Lives);
	}

	SECTION("nowhere where the episode is gone")
	{
		std::filesystem::rename(Files.Path / "Episodes" / "Three", Files.Path / "Episodes" / "Four");
		Tests::FShellRun Run = GoOn();
		CHECK_FALSE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, 400));
		CHECK_FALSE(Run.Game->IsOver());
	}
}

TEST_CASE("The menus of the game that an episode is for offer it, whatever it is built from", "[Jazz1][Jazz2][Shell][Episodes][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("OfferThree");
	Tests::WriteThree(Files, false);
	Tests::WriteEpisode(Files, "Alike", "name = \"Alike\"\nauthor = \"Somebody\"\ngame = \"jazz 2\"\nworld 1 levels = \"one\"\n");
	Tests::WriteLevel(Files, "Alike", "one", "from = \"jazz1/level0.000\"\nbegins = \"as it is\"\n");
	Tests::WriteEpisode(Files, "Cold", "game = \"jazz 1\"\nworld 1 levels = \"one\"\n");
	Tests::WriteLevel(Files, "Cold", "one", "from = \"christmaschronicles/xmas1.j2l\"\nbegins = \"as it is\"\n");
	Tests::WriteEpisode(Files, "Broken", "world 1 levels = \"one\"\n");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;

	const std::vector<FOtherEpisode> First = ReadMoreEpisodes(Host, EGame::Jazz1);
	REQUIRE(First.size() == 2);
	CHECK(First[0].Game == EEdition::ChristmasChronicles);
	CHECK(First[0].Name == "Cold");
	CHECK(First[0].Key == "*Cold");
	CHECK(First[1].Game == EEdition::Jazz1);
	CHECK(First[1].Name == "Three");
	const std::vector<FOtherEpisode> Second = ReadMoreEpisodes(Host, EGame::Jazz2);
	REQUIRE(Second.size() == 1);
	CHECK(Second[0].Author == "Somebody");
	for (const FOtherEpisode* Each : {&First[0], &First[1], &Second[0]})
	{
		INFO(Each->Name);
		CHECK(Each->Picture.Width > 100);
		CHECK(Each->Picture.Pixels.size() == static_cast<std::size_t>(Each->Picture.Width) * static_cast<std::size_t>(Each->Picture.Height));
		CHECK(std::ranges::any_of(Each->Picture.Pixels, [&](uint8 Pixel) { return Each->Picture.Colours[Pixel] != FColour{}; }));
	}
	std::erase_if(Host.Lent, [](const FInstalledEdition& Installed) { return Installed.Edition == EEdition::ChristmasChronicles; });
	CHECK(ReadMoreEpisodes(Host, EGame::Jazz1).size() == 1);
	Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;

	SECTION("The first game's menus begin their own")
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
		Run.Step(60);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 200);
		Run.Tap("M", 200);
		Run.Tap("Enter", 200);
		CHECK_FALSE(Run.Game->IsPlaying());
		SECTION("of this game")
		{
			Run.Tap("Down", 200);
			Run.Tap("Enter", 100);
			Tests::WaitForLevel(Run);
			CHECK(Tests::SaveFirst(Run, Host).Place.Episode == "Three");
			CHECK_FALSE(Host.WentTo);
		}
		SECTION("and lead to those of another")
		{
			Run.Tap("Enter", 100);
			REQUIRE(Host.WentTo);
			CHECK(Host.WentTo->Game == EEdition::ChristmasChronicles);
			REQUIRE(Host.WentTo->Visit);
			CHECK(Host.WentTo->Visit->Episode == "*Cold");
			CHECK(Host.WentTo->Visit->Home == EEdition::Jazz1);
		}
	}

	SECTION("The second's lead to one that is built from the first")
	{
		Host = Tests::HostOf(EEdition::Jazz2);
		Host.Player = Files.Path;
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
		Tests::GoToMainPage(Run);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 60);
		// Other games are the last line, and these the one before.
		Tests::Tap(Run, "Up", 2, 40);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 100);
		REQUIRE(Host.WentTo);
		CHECK(Host.WentTo->Game == EEdition::Jazz1);
		CHECK(Host.WentTo->Visit->Episode == "*Alike");
	}
}

TEST_CASE("Who plays an own episode from the other game's menus moves as in that", "[Jazz1][Jazz2][Shell][Episodes][Visit]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("MoveThree");
	Tests::WriteThree(Files, false);
	const auto HeightAfterLeaps = [&](EEdition Home, bool bHasFinished, std::string Episode)
	{
		Tests::FMadeUpHost Host = Tests::HostOf(Home);
		Host.Player = Files.Path;
		Host.Chosen.Finished = {bHasFinished, bHasFinished};
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{Home, std::move(Episode), 1, {EVisitor::SecondJazz}}});
		Tests::WaitForLevel(Run);
		Run.Step(60);
		// Only the second game's Jazz floats on his ears.
		Run.Play("0:+J 20:-J 25:J 30:J 35:J 40:J", 45);
		return Tests::SaveFirst(Run, Host).Moment->Play->Player.Y;
	};
	const int32 OfFirst = HeightAfterLeaps(EEdition::Jazz1, false, "*Three/two");
	const int32 OfSecond = HeightAfterLeaps(EEdition::Jazz2, true, "*Three/two");
	CHECK(OfFirst != OfSecond);
	CHECK(HeightAfterLeaps(EEdition::Jazz2, false, "*Three/two") == OfSecond);
	// A level of the game's own is played in its own style until both are finished.
	CHECK(HeightAfterLeaps(EEdition::Jazz2, false, "0") != OfSecond);
}
