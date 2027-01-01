#include "Jazz1/Shell/Shell.h"
#include "Settings/PlayerSettings.h"
#include "Support/FirstShell.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayerGames.h"

#include <algorithm>
#include <catch_amalgamated.hpp>
#include <iterator>
#include <utility>
#include <vector>

using namespace Carrotus;

namespace
{
	/** Whether the game stands still: the view would go along with somebody who runs on. */
	bool Stands(Tests::FShellRun& Run)
	{
		constexpr int32 UntilThen = 40;
		const auto Places = [&Run]
		{
			std::vector<std::pair<int32, int32>> All;
			std::ranges::transform(Run.Game->Latest().Layers, std::back_inserter(All), [](const FFrameLayer& Layer) { return std::pair{Layer.X, Layer.Y}; });
			return All;
		};
		Run.Step(UntilThen);
		const auto Then = Places();
		Run.Step(UntilThen);
		return Places() == Then;
	}

	Tests::FShellRun OpenFirst(Tests::FMadeUpHost& Host, int32 Players)
	{
		Jazz1::FStartAt Start{0, 0};
		Start.Party.Count = Players;
		return Tests::FirstShell::Open(EEdition::Jazz1, Host, Start);
	}

	void CheckLosses(Tests::FShellRun& Run)
	{
		constexpr std::string_view Right = "Gamepad_DPad_Right";
		constexpr std::string_view Pause = "Gamepad_Special_Left";
		Run.Press(Right, 1);
		CHECK_FALSE(Stands(Run));
		// One that nobody plays with.
		Run.Lose(0);
		CHECK_FALSE(Stands(Run));
		Run.Lose(1);
		CHECK(Stands(Run));
		// Back again, the player says when it goes on.
		Run.Find(1);
		CHECK(Stands(Run));
		Run.TapOn(1, Pause);
		Run.Press(Right, 1);
		CHECK_FALSE(Stands(Run));
		// With the other one it goes on as well.
		Run.Lose(1);
		CHECK(Stands(Run));
		Run.TapOn(0, Pause);
		Run.Press(Right, 0);
		CHECK_FALSE(Stands(Run));
	}
}

TEST_CASE("The first game waits for whoever loses the controller they play with", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	Tests::FShellRun Run = OpenFirst(Host, 1);
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);
	CheckLosses(Run);
}

TEST_CASE("It waits as soon as it can for a controller that is lost while a level begins", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = OpenFirst(Host, 1);
	Run.TapOn(0, "Gamepad_DPad_Right");
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Lose(0);
	Run.Step(200);
	CHECK(Stands(Run));
}

TEST_CASE("The second game waits for whoever loses the controller they play with", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	Jazz2::FStartAt Start;
	Start.Level = "castle1.j2l";
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Start);
	Tests::EnterLevel(Run);
	Run.Step(150);
	CheckLosses(Run);
}

TEST_CASE("A party waits for each of its controllers, whoever pressed something last", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 3;
	Tests::FShellRun Run = OpenFirst(Host, 2);
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);
	Run.Press("Gamepad_DPad_Right", 0);
	Run.Step(20);
	Run.Lose(2);
	CHECK_FALSE(Stands(Run));
	Run.Lose(1);
	CHECK(Stands(Run));
}

TEST_CASE("A party waits when all controllers are gone at once, one that nobody plays with among them", "[Jazz1][Shell][Party]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 3;
	Tests::FShellRun Run = OpenFirst(Host, 2);
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	Run.Step(150);
	Run.Press("Gamepad_DPad_Right", 0);
	Run.Step(20);
	Run.Lose(0);
	Run.Lose(1);
	Run.Lose(2);
	CHECK(Stands(Run));
}
