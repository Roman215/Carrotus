#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("The second game goes from its films over its menus into a level", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::OpenJazz2(Host);
	Run.Step(200);
	CHECK(Tests::Brightness(Run) > 0.05);
	// Escape twice, the second time soon after, leaves out all films there are.
	Run.Tap("Escape", 8);
	Run.Tap("Escape", 100);
	CHECK(Tests::Brightness(Run) > 0.5);
	Run.Tap("Enter", 100);
	CHECK(Run.Loudness(3) > 1000);
	// The main page, what to play, the episode, who plays, and how hard.
	for (int32 Page = 0; Page < 5; ++Page)
	{
		CAPTURE(Page);
		CHECK_FALSE(Tests::ShowsLevel(Run));
		Run.Tap("Enter", 60);
	}
	Tests::EnterLevel(Run);
	CHECK(Tests::ShowsLevel(Run));
	Run.Step(100);
	CHECK(Tests::Brightness(Run) > 0.5);
	CHECK(Run.Game->Previous() != nullptr);
	CHECK(Run.Loudness(3) > 1000);
	// The level's menu, and out of it by its last line and the question's yes.
	Run.Tap("Escape");
	CHECK_FALSE(Run.Game->IsPlaying());
	CHECK(Tests::ShowsLevel(Run));
	Run.Tap("Up");
	Run.Tap("Enter");
	Run.Tap("Left");
	Run.Tap("Enter", 200);
	CHECK_FALSE(Tests::ShowsLevel(Run));
	Tests::GoToMainPage(Run);
	Run.Tap("Escape");
	Run.Tap("Enter", 100);
	// The credits, which go by themselves after a key.
	CHECK_FALSE(Run.Game->IsOver());
	CHECK(Tests::Brightness(Run) > 0.3);
	Run.Tap("Enter", 250);
	CHECK(Run.Game->IsOver());
}

TEST_CASE("The logo of the second game's makers goes by itself and ends in white", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, {}, {1706, 720});
	Run.Step(20);
	// Out of the publisher's film, but not of what follows.
	Run.Tap("Escape", 60);
	Run.Step(700);
	CHECK(Tests::Brightness(Run) > 0.5);
	const auto IsWhite = [&]
	{
		const FColourSet& Colours = Run.Game->Latest().Colours.front();
		return std::ranges::all_of(Colours, [](const FColour& Colour) { return std::ranges::min(Colour) > 0xf0; });
	};
	CHECK_FALSE(IsWhite());
	CHECK(Tests::WaitFor(Run, IsWhite));
}

namespace
{
	/** The least light there is in what the first player sees. */
	int32 LeastLight(const Tests::FShellRun& Run)
	{
		const std::vector<uint8>& Corners = Run.Game->Latest().Views.front().Light.Corners;
		return Corners.empty() ? FFrameLight::Full : std::ranges::min(Corners);
	}
}

TEST_CASE("A game's first level comes out of the dark, and is as bright behind a page as it was before", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
	Tests::EnterLevel(Run);
	const int32 AtFirst = LeastLight(Run);
	Run.Step(120);
	const int32 Later = LeastLight(Run);
	CHECK(AtFirst < Later / 2);
	Run.Tap("F1", 30);
	REQUIRE_FALSE(Tests::ShowsLevel(Run));
	Run.Press("Escape");
	Run.Step(2);
	REQUIRE(Tests::ShowsLevel(Run));
	CHECK(LeastLight(Run) == Later);
}

TEST_CASE("A level of the second game that is loaded goes on where it was saved", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	const bool bAtOnce = GENERATE(false, true);
	CAPTURE(bAtOnce);
	Host.Chosen.Rules.bInstantLoads = bAtOnce;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"}, {888, 500});
	Tests::EnterLevel(Run);
	Run.Press("Right");
	Run.Step(150);
	Run.Release("Right");
	Run.Step(20);
	Run.Tap("F6", 20);
	CHECK_FALSE(Tests::ShowsLevel(Run));
	Run.Tap("Enter");
	Run.Type("Here");
	Run.Step(3);
	Run.Tap("Enter", 5);
	REQUIRE(Tests::ShowsLevel(Run));
	REQUIRE(Host.Files.contains("SAVEGAME.000"));
	const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.000")->second);
	REQUIRE(Saved);
	CHECK(Saved.Value().Name == "Here");
	CHECK(Saved.Value().HasPicture());
	REQUIRE(Saved.Value().Play);
	const int32 SavedAt = Saved.Value().Play->Steps;

	// Both play on for as long without a key.
	Run.Step(400);
	Run.Tap("F6", 20);
	Run.Tap("Down");
	Run.Tap("Enter");
	Run.Tap("Enter", 5);
	const TResult<Jazz2::FSavedLevel> First = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.001")->second);
	REQUIRE(First);
	Run.Tap("F5", 20);
	Run.Tap("Up");
	Run.Tap("Enter");
	CHECK(Tests::ShowsLevel(Run) == bAtOnce);
	Tests::EnterLevel(Run);
	// At once, it has been played already while the key came up.
	const int32 StepsOfEntering = bAtOnce ? 11 : 2;
	Run.Step(First.Value().Play->Steps - SavedAt - StepsOfEntering);
	Run.Tap("F6", 20);
	Run.Tap("Down");
	Run.Tap("Enter");
	Run.Tap("Enter", 5);
	const TResult<Jazz2::FSavedLevel> Second = Jazz2::ReadSavedLevel(Host.Files.find("SAVEGAME.001")->second);
	REQUIRE(Second);
	CHECK(Second.Value().Play->Steps == First.Value().Play->Steps);
	CHECK(Second.Value().Play->Players[0].X == First.Value().Play->Players[0].X);
	CHECK(Second.Value().Play->ObjectEnd == First.Value().Play->ObjectEnd);
	CHECK(Second.Value().Play->Events == First.Value().Play->Events);
}

TEST_CASE("The second game shows a recording while nobody touches it", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, 3000));
	Run.Step(200);
	CHECK(Tests::Brightness(Run) > 0.3);
	Run.Tap("SpaceBar", 120);
	CHECK_FALSE(Tests::ShowsLevel(Run));
	Tests::GoToMainPage(Run);
	Run.Tap("Enter", 60);
	CHECK(Tests::Brightness(Run) > 0.5);
}

TEST_CASE("The second game's recordings go the same way in a wide window", "[Jazz2]")
{
	constexpr int32 Steps = 5000;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Narrow = Tests::OpenJazz2(Host, Jazz2::FStartAt{});
	Tests::FShellRun Wide = Tests::OpenJazz2(Host, Jazz2::FStartAt{}, {1706, 480});
	REQUIRE(Tests::WaitFor(Narrow, [&] { return Tests::ShowsLevel(Narrow); }, 3000));
	REQUIRE(Tests::WaitFor(Wide, [&] { return Tests::ShowsLevel(Wide); }, 3000));
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		CAPTURE(Step);
		Narrow.Step();
		Wide.Step();
		REQUIRE(Tests::ShowsLevel(Narrow));
		REQUIRE(Narrow.CameraHeights() == Wide.CameraHeights());
	}
}

TEST_CASE("Fire ends a pause of the second game, and a pause stops the level", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
	Tests::EnterLevel(Run);
	Run.Step(100);
	Run.Tap("P");
	const auto Layers = Run.Game->Latest().Layers;
	Run.Press("Right");
	Run.Step(100);
	CHECK(Run.Game->Latest().Layers[Jazz2::PlayLayer].X == Layers[Jazz2::PlayLayer].X);
	Run.Tap("SpaceBar", 100);
	CHECK(Run.Game->Latest().Layers[Jazz2::PlayLayer].X != Layers[Jazz2::PlayLayer].X);
}
