#include "Guests/Planets.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Shell/LongList.h"
#include "Support/FirstShell.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <cstdlib>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	using namespace std::string_literals;

	Jazz1::FSavedGame SavedIn(const Tests::FMadeUpHost& Host, int32 Slot)
	{
		const auto File = Host.Files.find(Jazz1::SaveFile(Slot));
		REQUIRE(File != Host.Files.end());
		const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(File->second);
		REQUIRE(Saved);
		return Saved.Value();
	}

	Jazz2::FSavedLevel SecondSavedIn(const Tests::FMadeUpHost& Host, const std::string& File)
	{
		const auto Found = Host.Files.find(File);
		REQUIRE(Found != Host.Files.end());
		const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Found->second);
		REQUIRE(Saved);
		return Saved.Value();
	}

	void WaitForPlay(Tests::FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(150);
	}

	/** Saves in the first game, by a name or without one. */
	void Save(Tests::FShellRun& Run, int32 Slot, std::string_view Name = {})
	{
		Run.Tap("F6", WindowOpens);
		Run.GoToSlot(Slot);
		Run.Tap("Enter");
		Run.Type(Name);
		Run.Step(20 + 5 * static_cast<int32>(Name.size()));
		Run.Tap("Enter", 60);
	}

	/** Steps until the level that was loaded is there, from the key that chose it on. */
	int32 StepsToLoad(Tests::FShellRun& Run, int32 Slot)
	{
		const uint32 Sheet = Run.Game->SheetNumber();
		Run.Tap("F5", WindowOpens);
		Run.GoToSlot(Slot);
		Run.Press("Enter");
		int32 Steps = 0;
		while (!(Run.Game->IsPlaying() && Run.Game->SheetNumber() > Sheet) && Steps < LongWait)
		{
			Run.Step();
			++Steps;
		}
		Run.Release("Enter");
		return Steps;
	}
}

TEST_CASE("A long list goes along with what is chosen in it", "[Shell]")
{
	FLongList List{20, 8};
	CHECK_FALSE(List.IsWhole());
	CHECK_FALSE(List.HasAbove());
	CHECK_FALSE(List.Follow(7));
	CHECK(List.Follow(8));
	CHECK(List.First == 1);
	CHECK(List.HasAbove());
	CHECK(List.Follow(0));
	CHECK(List.First == 0);
	CHECK_FALSE(List.Follow(20));
	List.PutInMiddle(19);
	CHECK(List.First == 12);
	CHECK_FALSE(List.HasBelow());
	List.PutInMiddle(10);
	CHECK(List.First == 6);
	CHECK(List.PageFrom(10, 1) == 18);
	CHECK(List.PageFrom(18, 1) == 19);
	CHECK(List.PageFrom(3, -1) == 0);
	// From the lines below it.
	CHECK(List.PageFrom(21, -1) == 12);
	const FLongList Short{3, 8};
	CHECK(Short.IsWhole());
	CHECK(Short.Seen() == 3);
}

TEST_CASE("A game that is given no name is called after who plays and where", "[Jazz1][Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};

	SECTION("Lori, on a planet whose name is longer than the original has room for")
	{
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{1, 1, Jazz1::EDifficulty::Easy, Jazz1::EHero::Lori});
		WaitForPlay(Run);
		Save(Run, 0);
		CHECK(SavedIn(Host, 0).Name == "LORI TUBELECTRIC 2");
		CHECK(SavedIn(Host, 0).bNameIsMadeUp);
		CHECK(SavedIn(Host, 0).Moment != nullptr);
		CHECK(SavedIn(Host, 0).Party.Of(0) == Jazz1::EHero::Lori);
		// The original reads as much of it as it knows.
		const std::vector<uint8>& File = Host.Files.find("SAVE.0")->second;
		CHECK(std::string(File.begin(), File.begin() + 16) == "LORI TUBELECTRIC");

		// A made-up name gives way to the next, one of the player's own stays where they press Enter.
		Save(Run, 0, "Mine");
		CHECK(SavedIn(Host, 0).Name == "MINE");
		CHECK_FALSE(SavedIn(Host, 0).bNameIsMadeUp);
		Save(Run, 0);
		CHECK(SavedIn(Host, 0).Name == "MINE");
		Save(Run, 0, "    ");
		CHECK(SavedIn(Host, 0).Name == "MINE");
	}
	SECTION("The word for an empty slot loses the game, as it always did")
	{
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0, Jazz1::EDifficulty::Easy});
		WaitForPlay(Run);
		Save(Run, 0, "Empty");
		CHECK(SavedIn(Host, 0).Name == "EMPTY");
		const uint32 Sheet = Run.Game->SheetNumber();
		Run.Tap("F5", WindowOpens);
		Run.Tap("Enter", 200);
		CHECK(Run.Game->SheetNumber() == Sheet);
	}
	SECTION("Several, and the guardian that ends an episode")
	{
		Jazz1::FStartAt Start{18, 0, Jazz1::EDifficulty::Easy, Jazz1::EHero::Spaz};
		Start.Party.Count = 3;
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Start);
		WaitForPlay(Run);
		Save(Run, 0);
		CHECK(SavedIn(Host, 0).Name == "3P GUARDIAN");
	}
	SECTION("In the second game")
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l", .Character = 0x59});
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Tap("Enter", 20);
		CHECK(SecondSavedIn(Host, "SAVEGAME.000").Name == "Spaz Dungeon Dilemma");
		CHECK(SecondSavedIn(Host, "SAVEGAME.000").bNameIsMadeUp);
		CHECK(SecondSavedIn(Host, "SAVEGAME.000").Play);
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Type("Mine");
		Run.Step(10);
		Run.Tap("Enter", 20);
		CHECK(SecondSavedIn(Host, "SAVEGAME.000").Name == "Mine");
		CHECK_FALSE(SecondSavedIn(Host, "SAVEGAME.000").bNameIsMadeUp);
	}
}

TEST_CASE("There are slots enough for many games, and each list begins where the player was last", "[Jazz1][Jazz2][Shell]")
{
	SECTION("In the first game")
	{
		CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
		Tests::FMadeUpHost Host;
		{
			Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0, Jazz1::EDifficulty::Easy});
			WaitForPlay(Run);
			Save(Run, 0, "First");
			Save(Run, 12, "Far");
			CHECK(SavedIn(Host, 12).Name == "FAR");
			CHECK(Tests::LatestSlot(Host) == 12);
			// Up from the first there is the way back, and above that the last one.
			Run.Tap("F6", WindowOpens);
			Run.GoToSlot(0);
			Run.Tap("Up");
			Run.Tap("Up");
			Run.Tap("Enter");
			Run.Type("Last");
			Run.Step(20);
			Run.Tap("Enter", 60);
			CHECK(SavedIn(Host, 98).Name == "LAST");
			CHECK(Run.Game->IsPlaying());
			Host.Files.erase("SAVE.98");
			// Whole pages at once.
			Save(Run, 12, "Far");
			Run.Tap("F6", WindowOpens);
			Run.Tap("Right");
			Run.Tap("Right");
			Run.Tap("Left");
			Run.Tap("Enter");
			Run.Type("Page");
			Run.Step(20);
			Run.Tap("Enter", 60);
			CHECK(SavedIn(Host, 20).Name == "PAGE");
		}
		// The next time the program runs, from its main menu: the list ends with the last game.
		Tests::FShellRun Later = Open(EEdition::Jazz1, Host);
		GoToMenu(Later);
		Later.Tap("Down", 20);
		Later.Tap("Enter", 60);
		Later.Tap("Down", 20);
		Later.Tap("Enter", 60);
		CHECK_FALSE(Later.Game->IsPlaying());
		Later.Tap("Enter", 60);
		Later.Tap("Enter");
		WaitForPlay(Later);
		CHECK_FALSE(Later.Game->Failure());
	}
	SECTION("In the second")
	{
		CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
		Tests::FMadeUpHost Host;
		{
			Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
			Tests::EnterLevel(Run);
			Run.Step(50);
			Run.Tap("F6", 20);
			Run.GoToSlot(11);
			Run.Tap("Enter");
			Run.Tap("Enter", 20);
			CHECK(Host.Files.contains("SAVEGAME.011"));
			CHECK(Tests::LatestSlot(Host) == 11);
		}
		Tests::FShellRun Later = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Later);
		Later.Step(50);
		Later.Tap("F5", 20);
		CHECK_FALSE(Later.Game->IsPlaying());
		Later.Tap("Enter", 20);
		Tests::EnterLevel(Later);
		CHECK(Later.Game->IsPlaying());
	}
}

TEST_CASE("A game of the same world that is loaded in play goes on at once, with the song that is heard", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	const bool bAtOnce = GENERATE(true, false);
	const bool bWhole = GENERATE(true, false);
	CAPTURE(bAtOnce, bWhole);
	Host.Chosen.Rules.bInstantLoads = bAtOnce;
	Host.Chosen.Rules.bWholeSaves = bWhole;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0, Jazz1::EDifficulty::Easy});
	WaitForPlay(Run);
	Save(Run, 1);
	const int32 Start = SavedIn(Host, 1).Moment->Play->Player.X;
	Run.Play("5:+Right 60:-Right", 200);
	Save(Run, 0);
	const uint16 Steady = SavedIn(Host, 0).Moment->Play->Step;
	const int32 X = SavedIn(Host, 0).Moment->Play->Player.X;
	const double Bright = Run.Brightness();
	const int32 Steps = StepsToLoad(Run, 0);
	if (bAtOnce)
	{
		CHECK(Steps < 5);
	}
	else
	{
		CHECK(Steps > 30);
	}
	if (bAtOnce && bWhole)
	{
		// There from its first picture on.
		CHECK(Run.Brightness() > Bright * 0.8);
	}
	Run.Step(200);
	Save(Run, 1);
	const int32 Now = SavedIn(Host, 1).Moment->Play->Player.X;
	constexpr int32 MayStroll = 48;
	CHECK(std::abs(Now - (bWhole ? X : Start)) < MayStroll);
	CHECK((SavedIn(Host, 1).Moment->Play->Step > Steady) == bWhole);

	// Another world is a journey as ever.
	Jazz1::FSavedGame Elsewhere = SavedIn(Host, 0);
	Elsewhere.World = 1;
	Elsewhere.Moment = nullptr;
	Host.Files["SAVE.2"] = Jazz1::WriteSavedGame(Elsewhere, 1);
	CHECK(StepsToLoad(Run, 2) > 100);
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("The second game's loads are as short within a world", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	CHECK(WorldOfTileset("Castle1.j2t") == WorldOfTileset("castle1n.j2t"));
	CHECK(WorldOfTileset("Tube.j2t") == WorldOfTileset("TubeNite.j2t"));
	CHECK(WorldOfTileset("Diam1.j2t") != WorldOfTileset("Damn1.j2t"));
	CHECK(WorldOfTileset("somebodys.j2t") == "somebodys.j2t");
	Tests::FMadeUpHost Host;
	const bool bAtOnce = GENERATE(true, false);
	CAPTURE(bAtOnce);
	Host.Chosen.Rules.bInstantLoads = bAtOnce;
	const auto SaveIn = [&Host](const std::string& Level, int32 Slot)
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = Level});
		Tests::EnterLevel(Run);
		Run.Step(50);
		Run.Tap("F6", 20);
		Run.GoToSlot(Slot);
		Run.Tap("Enter");
		Run.Tap("Enter", 20);
	};
	SaveIn("castle1n.j2l", 0);
	SaveIn("carrot1.j2l", 1);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
	Tests::EnterLevel(Run);
	Run.Step(50);
	for (const int32 Slot : {0, 0, 1})
	{
		CAPTURE(Slot);
		const uint32 Sheet = Run.Game->SheetNumber();
		Run.Tap("F5", 20);
		Run.GoToSlot(Slot);
		Run.Press("Enter");
		int32 Steps = 0;
		for (; !Run.Game->IsPlaying() && Steps < 500; ++Steps)
		{
			Run.Step();
		}
		Run.Release("Enter");
		CHECK((Steps < 5) == (bAtOnce && Slot == 0));
		CHECK(Run.Game->SheetNumber() != Sheet);
		CHECK_FALSE(Run.Game->Failure());
		Run.Step(100);
		CHECK(Run.Loudness() > 500);
	}
}
