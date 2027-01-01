#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr std::string_view StagesFile = "Stages.txt";
	/** Longer than the way to another planet takes. */
	constexpr int32 LongWait = 1500;
	/** A window of the first game opens over some steps, and listens only then. */
	constexpr int32 WindowOpens = 40;

	void KeepStages(Tests::FMadeUpHost& Host, std::string_view Lines)
	{
		Host.Files[std::string(StagesFile)] = {Lines.begin(), Lines.end()};
	}

	std::string StagesOf(const Tests::FMadeUpHost& Host)
	{
		const auto File = Host.Files.find(StagesFile);
		return File != Host.Files.end() ? std::string(File->second.begin(), File->second.end()) : std::string();
	}

	void Tap(Tests::FShellRun& Run, std::string_view Key, int32 Times, int32 StepsAfter)
	{
		for (int32 Done = 0; Done < Times; ++Done)
		{
			Run.Tap(Key, StepsAfter);
		}
	}

	Tests::FShellRun OpenJazz1(Tests::FMadeUpHost& Host, std::optional<Jazz1::FStartAt> StartAt = {})
	{
		TResult<std::unique_ptr<IGameShell>> Game = Jazz1::FShell::Open(*Tests::PlayerGames().Find(EEdition::Jazz1), Host, StartAt);
		REQUIRE(Game);
		return Tests::FShellRun(std::move(Game.Value()), Host);
	}

	/** Through the title and the pages of a new game, played on hard. */
	void GoToEpisodesOfJazz1(Tests::FShellRun& Run)
	{
		Run.Step(100);
		Run.Tap("Escape", 100);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 100);
		Run.Tap("Down", 150);
		// The page takes no key while its picture still turns.
		Run.Tap("Enter", 200);
	}

	/** From the page of the episodes, by the line's letter. */
	void OpenStages(Tests::FShellRun& Run)
	{
		Run.Tap("T", 200);
		Run.Tap("Enter", 60);
	}

	void BeInLevel(Tests::FShellRun& Run)
	{
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
		Run.Step(100);
	}

	Jazz1::FSavedGame SaveJazz1(Tests::FShellRun& Run, const Tests::FMadeUpHost& Host)
	{
		Run.Tap("F6", WindowOpens);
		Run.Tap("Enter");
		Run.Type("Here");
		Run.Step(20);
		Run.Tap("Enter", 50);
		REQUIRE(Host.Files.contains("SAVE.0"));
		const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(Host.Files.at("SAVE.0"));
		REQUIRE(Saved);
		return Saved.Value();
	}

	/** Past the title to the episodes of a game for one. */
	void GoToEpisodesOfJazz2(Tests::FShellRun& Run)
	{
		Run.Step(20);
		Run.Tap("Escape", 8);
		Run.Tap("Escape", 100);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 60);
	}

	Jazz2::FSavedLevel SaveJazz2(Tests::FShellRun& Run, const Tests::FMadeUpHost& Host)
	{
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Tap("Enter", 5);
		REQUIRE(Host.Files.contains("SAVEGAME.000"));
		const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.at("SAVEGAME.000"));
		REQUIRE(Saved);
		return Saved.Value();
	}
}

TEST_CASE("The first game remembers the levels that were played", "[Jazz1][Shell][Stages]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	{
		Tests::FShellRun Run = OpenJazz1(Host);
		GoToEpisodesOfJazz1(Run);
		// Where nothing was played yet there is no stage select, and its key does nothing.
		Run.Tap("T", 200);
		CHECK(StagesOf(Host).empty());
		Run.Tap("Enter");
		BeInLevel(Run);
		CHECK(StagesOf(Host) == "0 0 0\n");
	}
	Tests::FShellRun Again = OpenJazz1(Host, Jazz1::FStartAt{4, 1});
	BeInLevel(Again);
	Tests::FShellRun Between = OpenJazz1(Host, Jazz1::FStartAt{3, 0});
	BeInLevel(Between);
	// In the order of the game, whichever was played first; a level begun by itself counts to the first episode.
	CHECK(StagesOf(Host) == "0 0 0\n0 3 0\n0 4 1\n");
}

TEST_CASE("The first game's stage select leads to a level that was played before", "[Jazz1][Shell][Stages]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;

	SECTION("Along the worlds, and down their levels")
	{
		KeepStages(Host, "0 0 0\n0 0 1\n0 1 0\n1 3 0\n1 4 0\n1 4 1\n");
		Tests::FShellRun Run = OpenJazz1(Host);
		GoToEpisodesOfJazz1(Run);
		OpenStages(Run);
		CHECK_FALSE(Run.Game->IsPlaying());
		// No further than to the first world, on to the third, and back by one; there is one level, and no other to go to.
		Tap(Run, "Left", 5, 30);
		Tap(Run, "Right", 2, 30);
		Tap(Run, "Left", 1, 30);
		Run.Tap("Down", 30);
		Run.Tap("Left", 30);
		Run.Tap("Down", 30);
		Run.Tap("Enter", 10);
		CHECK_FALSE(Run.Game->IsPlaying());
		BeInLevel(Run);
		const Jazz1::FSavedGame Saved = SaveJazz1(Run, Host);
		CHECK(Saved.World == 0);
		CHECK(Saved.Level == 1);
		CHECK(Saved.Difficulty == Jazz1::EDifficulty::Hard);
	}
	SECTION("It opens where the player was last, and the landing can be cut short")
	{
		KeepStages(Host, "0 0 0\n1 4 0\n1 4 1\n");
		Tests::FShellRun Run = OpenJazz1(Host);
		GoToEpisodesOfJazz1(Run);
		OpenStages(Run);
		Run.Tap("Enter", 20);
		const int32 Before = Run.StepsDone();
		Run.Tap("Escape");
		BeInLevel(Run);
		CHECK(Run.StepsDone() - Before < 300);
		const Jazz1::FSavedGame Saved = SaveJazz1(Run, Host);
		CHECK(Saved.World == 4);
		CHECK(Saved.Level == 1);
	}
	SECTION("Back to the episodes")
	{
		KeepStages(Host, "1 4 1\n");
		Tests::FShellRun Run = OpenJazz1(Host);
		GoToEpisodesOfJazz1(Run);
		OpenStages(Run);
		Run.Tap("Escape", 150);
		Run.Tap("Enter");
		BeInLevel(Run);
		CHECK(SaveJazz1(Run, Host).World == 0);
	}
	SECTION("What is damaged or no longer there is passed over")
	{
		KeepStages(Host, "nothing\n-1 0 0\n0 0 7\n0 77 0\n99 0 0\n1 3 0\n1 3");
		Tests::FShellRun Run = OpenJazz1(Host);
		GoToEpisodesOfJazz1(Run);
		OpenStages(Run);
		Run.Tap("Enter");
		BeInLevel(Run);
		CHECK(SaveJazz1(Run, Host).World == 3);
	}
}

TEST_CASE("The second game remembers the levels of its episodes, with a picture of each", "[Jazz2][Shell][Stages]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1n.j2l"});
		BeInLevel(Run);
		// One that was chosen by itself belongs to no episode.
		CHECK(Host.Files.empty());
	}
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "Castle1.j2l", .Episode = "Prince.j2e"});
		BeInLevel(Run);
		CHECK(StagesOf(Host) == "prince.j2e\tcastle1\n");
		REQUIRE(Host.Files.contains("castle1.view"));
		Run.Type("jjnxt");
		REQUIRE(Tests::WaitFor(Run, [&] { return !Run.Game->IsPlaying(); }));
		BeInLevel(Run);
		CHECK(StagesOf(Host) == "prince.j2e\tcastle1\nprince.j2e\tcastle1n\n");
		CHECK(Host.Files.contains("castle1n.view"));
	}
	// A level goes on the same whether its picture was still to be taken or not.
	const auto SeenLater = [&]
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l", .Episode = "prince.j2e"});
		BeInLevel(Run);
		return Tests::Seen(Run).Pixels;
	};
	const std::vector<FColour> WithPicture = SeenLater();
	Host.Files.erase("castle1.view");
	const bool bIsSame = SeenLater() == WithPicture;
	CHECK(bIsSame);
	// The picture is as large whatever the display's shape.
	const std::vector<uint8> View = Host.Files.at("castle1.view");
	Host.Files.erase("castle1.view");
	Tests::FShellRun Wide = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l", .Episode = "prince.j2e"}, {5120, 1440});
	BeInLevel(Wide);
	REQUIRE(Host.Files.contains("castle1.view"));
	CHECK(Host.Files.at("castle1.view").size() == View.size());
}

TEST_CASE("The picture kept of a level has none of what is beside the other game's panel", "[Jazz1][Jazz2][Shell][Stages]")
{
	CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	// As wide as here the level goes on to the lower edge on both sides of it.
	Tests::FMadeUpHost Host;
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l", .Episode = "prince.j2e"}, {5120, 1440});
	BeInLevel(Run);
	REQUIRE(Host.Files.contains("castle1.view"));
	const std::vector<FColour> WithPicture = Tests::Seen(Run).Pixels;
	// What is on the display goes on as if nothing had been.
	Tests::FShellRun Again = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l", .Episode = "prince.j2e"}, {5120, 1440});
	BeInLevel(Again);
	const bool bIsSame = Tests::Seen(Again).Pixels == WithPicture;
	CHECK(bIsSame);
}

TEST_CASE("The second game's stage select leads to a level that was played before", "[Jazz2][Shell][Stages]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	const auto OpenPage = [&]
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host);
		GoToEpisodesOfJazz2(Run);
		Run.Tap("Up", 60);
		Run.Tap("Enter", 60);
		return Run;
	};
	/** Who plays and how hard. */
	const auto Begin = [](Tests::FShellRun& Run)
	{
		Tap(Run, "Enter", 3, 60);
		BeInLevel(Run);
	};

	SECTION("Along the way of their episode, however they were found")
	{
		KeepStages(Host, "prince.j2e\tcarrot1\nprince.j2e\tcastle1n\nprince.j2e\tcastle1\n");
		Tests::FShellRun Run = OpenPage();
		// The page opens at the last, which is the first on the way.
		Tap(Run, "Down", 2, 20);
		Begin(Run);
		const Jazz2::FSavedLevel Saved = SaveJazz2(Run, Host);
		CHECK(Saved.Level == "carrot1");
		CHECK(Saved.Episode == "prince.j2e");
		CHECK(Saved.LeftLevel.empty());
	}
	SECTION("A level beside the way leads back to it")
	{
		KeepStages(Host, "prince.j2e\tcastle1n\nprince.j2e\tcarrot1\tcastle1n\n");
		Tests::FShellRun Run = OpenPage();
		Begin(Run);
		const Jazz2::FSavedLevel Saved = SaveJazz2(Run, Host);
		CHECK(Saved.Level == "carrot1");
		CHECK(Saved.LeftLevel == "castle1n");
	}
	SECTION("Back to the episodes")
	{
		KeepStages(Host, "prince.j2e\tcarrot1\n");
		Host.Files["carrot1.view"] = {1, 2, 3};
		Tests::FShellRun Run = OpenPage();
		CHECK(Tests::Brightness(Run) > 0.5);
		Run.Tap("Escape", 60);
		// The page is as it was opened: at the first episode.
		Begin(Run);
		CHECK(SaveJazz2(Run, Host).Level != "carrot1");
	}
	SECTION("What is not there is passed over")
	{
		KeepStages(Host, "prince.j2e\tcarrot1\nnowhere.j2e\tcastle1\nprince.j2e\tnowhere\nprince.j2e\n\n");
		Tests::FShellRun Run = OpenPage();
		Begin(Run);
		CHECK(SaveJazz2(Run, Host).Level == "carrot1");
	}
}
