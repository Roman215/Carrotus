#include "Support/EpisodeRun.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <format>
#include <utility>

using namespace Carrotus;

TEST_CASE("Things of the second game lead on in an own episode of the first, and are saved with it", "[Jazz1][Shell][Episodes][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Second, EEdition::Jazz2);
	const Tests::FScratchFolder Files("LentThree");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Lent.push_back(*Tests::PlayerGames().Find(EEdition::Jazz2));
	Host.Player = Files.Path;
	// Its own signs that lead to a secret level are not among this one's things.
	constexpr std::string_view Model = "jazz1/level0.000";
	constexpr std::string_view Gems = "@63";

	SECTION("to the next level, or to a secret one")
	{
		const bool bIsSecret = GENERATE(false, true);
		CAPTURE(bIsSecret);
		Tests::WriteThree(Files, false);
		Tests::WriteLevel(Files, "Three", "one", Tests::LevelAround(Model, bIsSecret ? "@17:1" : "@17", "secret = \"hidden\"\n"));
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three")});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		CHECK(Tests::SaveFirst(Run, Host).Place.Level == (bIsSecret ? "hidden" : "two"));
	}

	SECTION("with what is left of them")
	{
		const auto GemsIn = [](const Jazz1::FSavedGame& Game)
		{
			REQUIRE(Game.Moment);
			const std::shared_ptr<const Jazz2::FPlayState> Things = Jazz2::ReadKeptPlay(Game.Moment->Annex);
			REQUIRE(Things != nullptr);
			constexpr uint8 RedGem = 63;
			return std::ranges::count_if(Things->Objects, [](const Jazz2::FObject& Object) { return Object.Number == RedGem && Object.Behaviour == Jazz2::EBehaviour::Pickup; });
		};
		Tests::WriteThree(Files, false);
		Tests::WriteLevel(Files, "Three", "one", Tests::LevelAround(Model, Gems));
		Jazz1::FSavedGame Saved;
		{
			Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, false, Tests::VisitTo("*Three")});
			Tests::WaitForLevel(Run);
			Saved = Tests::SaveFirst(Run, Host);
		}
		REQUIRE(Saved.Moment);
		CHECK(Saved.Moment->Play->Player.Score > 0);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz1, true});
		Run.Step(60);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		Tests::WaitForLevel(Run);
		const Jazz1::FSavedGame Now = Tests::SaveFirst(Run, Host);
		CHECK(GemsIn(Now) == GemsIn(Saved));
		CHECK(Now.Moment->Play->Player.Score == Saved.Moment->Play->Player.Score);
	}
}

TEST_CASE("Things of the first game lead on in an own episode of the second, and are heard and saved with it", "[Jazz2][Shell][Episodes][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1);
	const Tests::FScratchFolder Files("LentThreeOfSecond");
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	const FVisit Visit{EEdition::Jazz2, "*Three", 1, {EVisitor::SecondJazz}};
	constexpr std::string_view Home = "jazz1/level1.000";
	constexpr uint8 Item = 0x0b;
	const auto WriteOne = [&](uint8 Kind)
	{
		constexpr std::string_view Model = "jazz2/castle1.j2l";
		const std::string Thing = std::format("secret = \"hidden\"\nthing.130 = \"{}/{}\"\n", Home, Tests::EventOfKind(Home, Kind));
		Tests::WriteEpisode(Files, "Three", Tests::Three);
		Tests::WriteLevel(Files, "Three", "one", Tests::LevelAround(Model, "@130", Thing));
		Tests::WriteLevel(Files, "Three", "two", "from = \"jazz2/castle1.j2l\"\nbegins = \"as it is\"\n");
		Tests::WriteLevel(Files, "Three", "hidden", "from = \"jazz2/carrot1.j2l\"\nbegins = \"as it is\"\nis secret = \"yes\"\n");
		Tests::WriteLevel(Files, "Three", "last", "from = \"jazz2/carrot1.j2l\"\nbegins = \"as it is\"\n");
	};

	SECTION("to the next level, or to a secret one")
	{
		const bool bIsSecret = GENERATE(false, true);
		CAPTURE(bIsSecret);
		WriteOne(bIsSecret ? Tests::ExitSign : Tests::EndSign);
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit});
		Tests::WaitForLevel(Run);
		Tests::WaitForNext(Run);
		const Jazz2::FSavedLevel Saved = Tests::SaveSecond(Run, Host);
		CHECK(Saved.Level == (bIsSecret ? "*Three/hidden" : "*Three/two"));
		REQUIRE(Saved.Play);
		CHECK(Saved.Play->First.Regions.empty());
	}

	SECTION("with what is left of them")
	{
		const auto Left = [](const Jazz2::FSavedLevel& Game)
		{
			REQUIRE(Game.Play);
			REQUIRE(Game.Play->First.Regions.size() == 1);
			const Jazz1::FPlayState& Play = Game.Play->First.Regions[0].Play;
			return std::pair(std::ranges::count_if(Play.Grid, [](uint16 Cell) { return Cell >> 8 != 0; }), std::ranges::count_if(Play.ObjectUsed, [](uint8 bUsed) { return bUsed != 0; }));
		};
		WriteOne(Item);
		Jazz2::FSavedLevel Saved;
		{
			Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit});
			Tests::WaitForLevel(Run);
			Run.Step(20);
			Saved = Tests::SaveSecond(Run, Host);
		}
		CHECK(Left(Saved).first > 0);
		CHECK(Saved.Play->Players[0].Score > 0);
		const bool bHasFirstGame = GENERATE(true, false);
		CAPTURE(bHasFirstGame);
		if (!bHasFirstGame)
		{
			std::erase_if(Host.Lent, [](const FInstalledEdition& Each) { return Each.Edition == EEdition::Jazz1; });
		}
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, true});
		Tests::GoToMainPage(Run);
		Run.Tap("Down", 30);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		Tests::WaitForLevel(Run);
		const Jazz2::FSavedLevel Now = Tests::SaveSecond(Run, Host);
		REQUIRE(Now.Play);
		CHECK(Now.Play->Players[0].Score == Saved.Play->Players[0].Score);
		if (bHasFirstGame)
		{
			CHECK(Left(Now) == Left(Saved));
		}
		CHECK(Now.Play->First.Regions.empty() == !bHasFirstGame);
	}

	SECTION("with their sounds")
	{
		Host.Chosen.Sound.MusicVolume = 0;
		constexpr uint8 Spring = 0x1d;
		WriteOne(Spring);
		const auto LoudnessOfLevel = [&]
		{
			Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, Visit});
			Tests::WaitForLevel(Run);
			// All grows louder from nothing.
			Run.Loudness(2);
			int32 Loudest = 0;
			for (int32 Time = 0; Time < 20; ++Time)
			{
				// None is over yet by the clock of the play.
				Run.Step(6);
				Loudest = std::max(Loudest, Run.Loudness());
			}
			return Loudest;
		};
		const int32 With = LoudnessOfLevel();
		std::erase_if(Host.Lent, [](const FInstalledEdition& Each) { return Each.Edition == EEdition::Jazz1; });
		const int32 Without = LoudnessOfLevel();
		CAPTURE(With, Without);
		CHECK(With > Without + 1000);
	}
}
