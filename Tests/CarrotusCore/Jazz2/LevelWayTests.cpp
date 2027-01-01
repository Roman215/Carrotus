#include "Guests/Planets.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Support/Jazz2Game.h"
#include "Support/Jazz2Shell.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <set>

using namespace Carrotus;

namespace
{
	constexpr FDisplaySize Area{2560, 1440};
	/** From the first star to the landing it takes more than this, and a level is read in less. */
	constexpr int32 NoFlightYet = 300;
	constexpr int32 LongerThanAnyWay = 1500;

	Tests::FMadeUpHost HostWithBoth(EHud Hud)
	{
		Tests::FMadeUpHost Host;
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
		Host.Chosen.Display.SecondHud = Hud;
		return Host;
	}

	/** The menus have a sheet of their own, and levels have odd numbers. */
	bool IsOnWay(const Tests::FShellRun& Run) { return !Tests::ShowsLevel(Run) && Run.Game->SheetNumber() > 2; }

	/** Of all that is seen, from 0 for black to 255. */
	int32 MeanLight(const Tests::FShellRun& Run)
	{
		const FColourRaster Picture = Tests::Seen(Run);
		int64 Sum = 0;
		for (const FColour& Colour : Picture.Pixels)
		{
			Sum += Colour[1];
		}
		return static_cast<int32>(Sum / std::max<std::ptrdiff_t>(1, std::ssize(Picture.Pixels)));
	}

	int32 StepsToLevel(Tests::FShellRun& Run)
	{
		const int32 Before = Run.StepsDone();
		REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, LongerThanAnyWay));
		return Run.StepsDone() - Before;
	}

	void GoToNextLevel(Tests::FShellRun& Run)
	{
		Run.Step(100);
		Run.Type("jjnxt");
		REQUIRE(Tests::WaitFor(Run, [&] { return !Tests::ShowsLevel(Run); }, LongerThanAnyWay));
	}
}

TEST_CASE("There is a planet for every level of the second game", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	const EEdition Edition = GENERATE(EEdition::Jazz2, EEdition::ChristmasChronicles);
	CARROTUS_REQUIRE_EDITION(Folder, Edition);
	const FInstalledEdition* const HolidayHare = Tests::PlayerGames().Find(EEdition::HolidayHare95);
	const FPlanets Planets(FirstFolder, HolidayHare != nullptr ? std::optional(FGameFolder(HolidayHare->Folder())) : std::nullopt);
	std::set<std::string> Keys;
	for (const std::string& Name : Folder.Names(".j2l"))
	{
		const TResult<Jazz2::FLevelFile> Level = Jazz2::ReadLevelFile(Folder.Read(Name).Value());
		if (!Level)
		{
			continue;
		}
		CAPTURE(Name, Level->Tileset);
		const FWorldAfar World = Planets.Find(Level->Tileset, Level->Name);
		Keys.insert(World.Key);
		CHECK_FALSE(World.Planet.Name.empty());
		REQUIRE(World.Planet.Pixels.size() == std::size_t{Jazz1::FPlanet::Width} * Jazz1::FPlanet::Height);
		CHECK(std::ranges::count_if(World.Planet.Pixels, [](uint8 Number) { return Number != 0; }) > 1000);
		// The stars change the numbers of the upper half as they fly over them.
		CHECK(std::ranges::none_of(std::span(World.Planet.Pixels).first(std::size_t{Jazz1::FPlanet::Width} * 51), [](uint8 Number) { return Number > 0x8f; }));
		CHECK(std::ranges::all_of(World.Planet.Colours, [](const FColour& Colour) { return std::ranges::max(Colour) < 64; }));
	}
	CHECK(Keys.contains("CARROTUS") == (Edition == EEdition::Jazz2));
	CHECK((Keys.contains("DIAMONDUS") && Keys.contains("HOLIDAIUS")));

	const FWorldAfar HomeMade = Planets.Find("Rabbits.j2t", "My first level");
	CHECK(HomeMade.Key == "rabbits.j2t");
	CHECK(HomeMade.Planet.Name == "MY FIRST LEVEL");
}

TEST_CASE("With the first game's HUD another world of the second is reached through the stars", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host = HostWithBoth(EHud::FirstGame);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"}, Area);
	REQUIRE(Tests::WaitFor(Run, [&] { return IsOnWay(Run); }));
	Run.Step();
	const FFrame& Way = Run.Game->Latest();
	CHECK((Way.Height == 200 && Way.Width >= 320));
	CHECK(Run.Game->Scale().Y > Run.Game->Scale().X);
	CHECK_FALSE(Run.Game->IsPlaying());

	SECTION("The flight is heard and ends in white, out of which the level comes")
	{
		CHECK(StepsToLevel(Run) > NoFlightYet);
		CHECK(MeanLight(Run) > 200);
		Run.Step(40);
		CHECK(MeanLight(Run) < 130);
		CHECK(Run.Game->IsPlaying());
	}
	SECTION("Escape cuts it short")
	{
		Run.Step(150);
		Run.Tap("Escape", 1);
		CHECK(StepsToLevel(Run) < 10);
		Run.Step(30);
		CHECK(Run.Game->IsPlaying());
	}
	SECTION("The next level of the same world is near, and one of another is not")
	{
		StepsToLevel(Run);
		GoToNextLevel(Run);
		CHECK(StepsToLevel(Run) < NoFlightYet);
		GoToNextLevel(Run);
		CHECK(StepsToLevel(Run) > NoFlightYet);
	}
	SECTION("Who turns to the second game's HUD goes that game's way again")
	{
		StepsToLevel(Run);
		Host.Chosen.Display.SecondHud = EHud::SecondGame;
		GoToNextLevel(Run);
		CHECK_FALSE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run) || IsOnWay(Run); }, 10));
		StepsToLevel(Run);
	}
}

TEST_CASE("Without the first game, or with its own HUD, the second shows its own picture between levels", "[Jazz1][Jazz2][Hud]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const bool bHasFirst = GENERATE(true, false);
	Tests::FMadeUpHost Host = HostWithBoth(bHasFirst ? EHud::SecondGame : EHud::FirstGame);
	if (!bHasFirst)
	{
		Host.Lent.clear();
	}
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"}, Area);
	bool bWasOnWay = false;
	REQUIRE(Tests::WaitFor(Run,
		[&]
		{
			bWasOnWay = bWasOnWay || IsOnWay(Run);
			return Tests::ShowsLevel(Run);
		},
		NoFlightYet));
	CHECK_FALSE(bWasOnWay);
}
