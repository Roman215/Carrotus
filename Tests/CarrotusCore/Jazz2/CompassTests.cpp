#include "Jazz2/Picture/FrontWalls.h"
#include "Presentation/GuideArrows.h"
#include "Support/EpisodeRun.h"
#include "Support/GuidedLevel.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <set>
#include <utility>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz2;
using namespace Carrotus::Tests::Guided;

namespace
{
	constexpr uint32 KeyOfArrows = 0xa0000000;
	constexpr uint32 KeyOfGlow = 0xb0000000;
	constexpr double Around = 50.0;
}

TEST_CASE("An arrow goes around a player of the second game and points to what is nearest", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level;
	std::optional<FWay> Before;
	double Turned = 0.0;
	for (const FPlayerInput& Held : Tests::HeldKeys(5, 1500))
	{
		Level.Step(Held);
		const std::vector<FFrameItem> Arrows = Level.Painted(KeyOfArrows);
		REQUIRE(Arrows.size() == 1);
		const FWay Now = Level.WayTo(Arrows[0]);
		REQUIRE(std::abs(Now.Length() - Around) < 0.1);
		// It goes around instead of leaping.
		REQUIRE((!Before || Now.AngleTo(*Before) < 0.21));
		Turned += Before ? Now.AngleTo(*Before) : 0.0;
		Before = Now;
		std::set<std::pair<uint8, uint32>> Keys;
		for (const FFrameItem& Item : Level.Picture.Latest().Items)
		{
			REQUIRE((Item.Key == 0 || (Item.Key & KindOfKey) < KeyOfArrows || Keys.emplace(Item.Layer, Item.Key).second));
		}
	}
	CHECK(Turned > 1.0);

	Level.Step({}, 100);
	const std::vector<FThingLeft> Left = Level.Left();
	REQUIRE(Level.Painted(KeyOfArrows).size() == 1);
	const FWay Shown = Level.WayTo(Level.Painted(KeyOfArrows)[0]);
	const double Least = Level.WayTo(*std::ranges::min_element(Left, {}, [&](const FThingLeft& Thing) { return Level.WayTo(Thing).Length(); })).Length();
	CHECK(std::ranges::any_of(Left, [&](const FThingLeft& Thing) { return Level.WayTo(Thing).Length() < Least + 26.0 && Level.WayTo(Thing).AngleTo(Shown) < 0.1; }));
}

TEST_CASE("Once nothing is left in a level of the second game an arrow of another colour points to each way out", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level;
	Level.Step({}, 5);
	REQUIRE(Level.Painted(KeyOfArrows).size() == 1);
	const FFrameItem Before = Level.Painted(KeyOfArrows)[0];
	TakeAll(*Level.State, Level.Left());
	for (int32 Step = 0; Step < 60; ++Step)
	{
		Level.Picture.Step(*Level.State, Level.Output);
	}
	const std::vector<FThingLeft> Ways = Level.Left();
	const std::vector<FFrameItem> Arrows = Level.Painted(KeyOfArrows);
	REQUIRE(CountOf(Ways, EKind::Exit) > 0);
	REQUIRE(Arrows.size() == Ways.size());
	for (std::size_t Index = 0; Index < Ways.size(); ++Index)
	{
		CHECK(Arrows[Index].Ink.Set != Before.Ink.Set);
		CHECK(Level.WayTo(Arrows[Index]).AngleTo(Level.WayTo(Ways[Index])) < 0.1);
	}
}

TEST_CASE("Each kind the second game's arrow can show is there without the others", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level;
	const auto ShowsOnly = [&Level](const FGuideWishes& Wishes, EGuided Guided) {
		Level.Picture.ShowWhatIsLeft(Wishes);
		Level.Step();
		const std::vector<FFrameItem> Arrows = Level.Painted(KeyOfArrows);
		CHECK(!Arrows.empty());
		CHECK(std::ranges::all_of(Arrows, [Guided](const FFrameItem& Arrow) { return Arrow.Ink.Set == static_cast<uint8>(Guided); }));
	};
	constexpr FGuideWishes Enemies{.bEnemies = true};
	constexpr FGuideWishes Items{.bItems = true};
	Level.Step({}, 5);
	const std::vector<FThingLeft> All = Level.Left();
	CHECK(CountOf(All, EKind::Enemy) > 0);
	CHECK(CountOf(All, EKind::Item) > 0);
	CHECK(std::ssize(Level.Left(Enemies)) == CountOf(All, EKind::Enemy));
	CHECK(std::ssize(Level.Left(Items)) == CountOf(All, EKind::Item));
	ShowsOnly(Enemies, EGuided::Enemy);
	ShowsOnly(Items, EGuided::Item);
	ShowsOnly({.bWaysOut = true}, EGuided::Exit);
	ShowsOnly({.bItems = true, .bWaysOut = true}, EGuided::Item);
	TakeAll(*Level.State, Level.Left(Items));
	ShowsOnly({.bItems = true, .bWaysOut = true}, EGuided::Exit);
	ShowsOnly(FGuideWishes::Everything(), EGuided::Enemy);
	Level.Picture.ShowWhatIsLeft(Items);
	Level.Step();
	CHECK(Level.Painted(KeyOfArrows).empty());
}

TEST_CASE("Coins behind a wall of the second game shine through it for whoever wants to know what is left", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level;
	const FFrontWalls Walls(Level.World);
	Level.Step({}, 5);
	FPlayer& P = Level.State->Players[0];
	P.X = 181 * TileSize * PixelUnits;
	P.Y = 36 * TileSize * PixelUnits;
	Level.Step({}, 60);
	const std::vector<FThingLeft> Left = Level.Left();
	const auto IsBehind = [&Walls](const FThingLeft& Thing) {
		return Thing.Object != 0 && std::ranges::any_of(std::array{0, 1, 2}, [&](int32 Layer) { return Walls.Has(Layer, Thing.Place.X / TileSize, Thing.Place.Y / TileSize); });
	};
	const std::ptrdiff_t Behind = std::ranges::count_if(Left, IsBehind);
	CHECK(Behind >= 8);
	CHECK(std::ssize(Level.Painted(KeyOfGlow)) == Behind);
	Level.Picture.ShowWhatIsLeft({});
	Level.Step();
	CHECK(Level.Painted(KeyOfGlow).empty());
	CHECK(Level.Painted(KeyOfArrows).empty());
}

TEST_CASE("The dusk behind a pause falls on the arrow, and a saved game's picture has none", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	std::vector<std::vector<uint8>> Pictures;
	for (const bool bIsShown : {false, true})
	{
		Tests::FMadeUpHost Host;
		Host.Chosen.Rules.bShowsEnemies = bIsShown;
		Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Run);
		Run.Step(30);
		const auto IsInFront = [&Run]() -> std::optional<bool> {
			const FFrame& Frame = Run.Game->Latest();
			const auto Arrow = std::ranges::find(Frame.Items, KeyOfArrows, &FFrameItem::Key);
			return Arrow == Frame.Items.end() ? std::nullopt : std::optional(static_cast<std::size_t>(Arrow - Frame.Items.begin()) >= Frame.FrontFrom);
		};
		CHECK(IsInFront() == (bIsShown ? std::optional(true) : std::nullopt));
		Run.Tap("P", 20);
		CHECK(IsInFront() == (bIsShown ? std::optional(false) : std::nullopt));
		Run.Tap("P", 20);
		Pictures.push_back(Tests::SaveSecond(Run, Host).Picture);
	}
	CHECK_FALSE(Pictures[0].empty());
	CHECK((Pictures[0] == Pictures[1]));
}

TEST_CASE("The helper of the second game is there when it is wanted, but not in a battle nor in what others have played", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	const auto CountArrows = [](const Tests::FShellRun& Run) { return std::ranges::count_if(Run.Game->Latest().Items, [](const FFrameItem& Item) { return (Item.Key & KindOfKey) == KeyOfArrows; }); };

	SECTION("as its line in the menu says")
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
		Tests::EnterLevel(Run);
		Run.Step(20);
		CHECK(CountArrows(Run) == 0);
		Run.Tap("Escape", 40);
		for (int32 Line = 0; Line < 3; ++Line)
		{
			Run.Tap("Down", 20);
		}
		Run.Tap("Enter", 60);
		for (int32 Line = 0; Line < 5; ++Line)
		{
			Run.Tap("Down", 20);
		}
		Run.Tap("Enter", 60);
		for (int32 Line = 0; Line < 6; ++Line)
		{
			Run.Tap("Down", 20);
		}
		Run.Tap("Enter", 20);
		CHECK(Host.Chosen.Rules.Guides() == FGuideWishes{.bEnemies = true});
		Run.Tap("Enter", 20);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 20);
		CHECK(Host.Chosen.Rules.Guides() == FGuideWishes{.bItems = true});
		Run.Tap("Down", 20);
		Run.Tap("Enter", 20);
		CHECK(Host.Chosen.Rules.Guides() == FGuideWishes{.bItems = true, .bWaysOut = true});
		Run.Tap("Escape", 40);
		Run.Tap("Escape", 40);
		CHECK(Run.Game->IsPlaying());
		CHECK(CountArrows(Run) == 1);
	}

	SECTION("in a game that goes on")
	{
		Host.Chosen.Rules.bShowsItems = true;
		FSavedLevel Saved;
		{
			Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
			Tests::EnterLevel(Run);
			CHECK(CountArrows(Run) == 1);
			Saved = Tests::SaveSecond(Run, Host);
		}
		const bool bIsBattle = GENERATE(false, true);
		CAPTURE(bIsBattle);
		Saved.Mode = bIsBattle ? EGameMode::Battle : EGameMode::Single;
		Host.Files["SAVEGAME.000"] = WriteSavedLevel(Saved);
		Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
		Tests::GoToMainPage(Run);
		Run.Tap("Down", 30);
		Run.Tap("Enter", 60);
		Run.Tap("Enter");
		REQUIRE(Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(5);
		CHECK(CountArrows(Run) == (bIsBattle ? 0 : 1));
	}

	SECTION("and never in a recording, which the title shows after a while")
	{
		Host.Chosen.Rules.bShowsItems = true;
		Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
		REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, 10000));
		Run.Step(100);
		CHECK(Tests::ShowsLevel(Run));
		CHECK(CountArrows(Run) == 0);
	}
}
