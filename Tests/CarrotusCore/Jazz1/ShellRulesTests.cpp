#include "Jazz1/Formats/SavedGame.h"
#include "Support/FirstShell.h"

#include <catch_amalgamated.hpp>

#include <utility>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	void WaitForPlay(Tests::FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(100);
	}

	/** Saves in the uppermost place, which is in use from the second time on, and says what was saved. */
	Jazz1::FSavedGame Save(Tests::FShellRun& Run, const Tests::FMadeUpHost& Host)
	{
		Run.Tap("F6", WindowOpens);
		Run.Tap("Enter");
		Run.Type("A");
		Run.Step(20);
		Run.Tap("Enter", 100);
		REQUIRE(Host.Files.contains("SAVE.0"));
		const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(Host.Files.at("SAVE.0"));
		REQUIRE(Saved);
		return Saved.Value();
	}

	void LoadInPlay(Tests::FShellRun& Run)
	{
		const uint32 Sheet = Run.Game->SheetNumber();
		Run.Tap("F5", WindowOpens);
		Run.Tap("Enter");
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying() && Run.Game->SheetNumber() > Sheet; }));
		Run.Step(100);
	}

	/** From the main menu, whose second line it is. */
	void LoadFromMenu(Tests::FShellRun& Run)
	{
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		WaitForPlay(Run);
	}

	bool IsSlow(const Tests::FShellRun& Run)
	{
		return Run.Game->Rate() != VgaRate;
	}
}

TEST_CASE("Slow motion ends with a level, or stays on where the player wants that", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const bool bStays = GENERATE(false, true);
	CAPTURE(bStays);
	Tests::FMadeUpHost Host;
	Host.Chosen.Rules.bSlowMotionStays = bStays;

	SECTION("In the next level, in a loaded one and in the menus' recordings")
	{
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{});
		WaitForPlay(Run);
		Save(Run, Host);
		Run.Tap("T");
		REQUIRE(IsSlow(Run));
		TypeCheat(Run, Folder, Jazz1::ECheat::SkipLevel);
		REQUIRE(WaitFor(Run, [&] { return !ShowsLevel(Run); }));
		WaitForPlay(Run);
		CHECK(IsSlow(Run) == bStays);
		if (!bStays)
		{
			Run.Tap("T");
		}
		LoadInPlay(Run);
		CHECK(IsSlow(Run) == bStays);

		Run.Tap("Escape", WindowOpens);
		Run.Tap("Up");
		Run.Tap("Enter", 200);
		REQUIRE_FALSE(ShowsLevel(Run));
		GoToMenu(Run);
		// Left alone, the menu shows a recorded bonus stage and then a level.
		constexpr int32 LongestRecording = 6000;
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		CHECK_FALSE(IsSlow(Run));
		REQUIRE(WaitFor(Run, [&] { return ShowsLevel(Run); }, LongestRecording));
		Run.Step(100);
		CHECK_FALSE(IsSlow(Run));
		Run.Tap("Q", 200);
		LoadFromMenu(Run);
		CHECK(IsSlow(Run) == bStays);
	}
	SECTION("In a bonus stage and after it")
	{
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, EarnsStage);
		WaitForPlay(Run);
		Run.Tap("T");
		EarnBonusStage(Run, Folder);
		CHECK(IsSlow(Run) == bStays);
	}
}

TEST_CASE("A loaded game counts its planet again, or numbers it by its place", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const bool bRight = GENERATE(false, true);
	CAPTURE(bRight);
	Tests::FMadeUpHost Host;
	Host.Chosen.Rules.bRightPlanetNumbers = bRight;
	// Who goes on in the middle of a level does not come to its planet once more.
	Host.Chosen.Rules.bWholeSaves = false;
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	BeginNewGame(Run);
	CHECK(Save(Run, Host).Worlds == 1);
	LoadInPlay(Run);
	CHECK(Save(Run, Host).Worlds == (bRight ? 1 : 2));

	// The number that a game was saved with is mended too, and the way to the next planet goes on from there.
	Host.Chosen.Rules.bRightPlanetNumbers = true;
	LoadInPlay(Run);
	CHECK(Save(Run, Host).Worlds == 1);
	for (const auto& [World, Level] : {std::pair{0, 1}, std::pair{1, 0}, std::pair{1, 1}, std::pair{2, 0}, std::pair{2, 1}, std::pair{18, 0}})
	{
		CAPTURE(World, Level);
		TypeCheat(Run, Folder, Jazz1::ECheat::SkipLevel);
		REQUIRE(WaitFor(Run, [&] { return !ShowsLevel(Run); }));
		WaitForPlay(Run);
		const Jazz1::FSavedGame Saved = Save(Run, Host);
		REQUIRE(Saved.World == World);
		REQUIRE(Saved.Level == Level);
		CHECK(Saved.Worlds == (World == 18 ? 4 : World + 1));
	}
}
