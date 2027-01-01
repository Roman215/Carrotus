#include "Support/FirstShell.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	constexpr FRumble Still{};
	/** Of a controller and of the keyboard: to the right, and to jump. */
	using FKeys = std::array<std::string_view, 2>;
	constexpr FKeys Buttons{"Gamepad_DPad_Right", "Gamepad_FaceButton_Bottom"};
	constexpr FKeys Keys{"Right", "SpaceBar"};
	/** Long enough to run into somebody. */
	constexpr int32 LongRun = 2000;

	/** Somebody runs and leaps on until a controller shakes, if one does. It is the only one then. */
	std::optional<int32> WhoseShakes(Tests::FShellRun& Run, const FKeys& With, int32 Controller = 0)
	{
		constexpr int32 LeapsEvery = 60;
		Run.Press(With[0], Controller);
		for (int32 Step = 0; Step < LongRun; ++Step)
		{
			if (Step % LeapsEvery == 0)
			{
				Run.Press(With[1], Controller);
			}
			else if (Step % LeapsEvery == LeapsEvery / 2)
			{
				Run.Release(With[1], Controller);
			}
			Run.Step();
			const FRumbles Now = Run.Game->Shaking();
			for (std::size_t Number = 0; Number < Now.size(); ++Number)
			{
				if (Now[Number] != Still)
				{
					CHECK(std::ranges::count(Now, Still) == ControllerCount - 1);
					return static_cast<int32>(Number);
				}
			}
		}
		return std::nullopt;
	}

	/** Somebody alone runs on until they are hurt, with the second of the controllers, then on the keyboard. */
	void CheckAlone(Tests::FMadeUpHost& Host, const std::function<Tests::FShellRun()>& Begin)
	{
		{
			Tests::FShellRun Run = Begin();
			REQUIRE(WhoseShakes(Run, Buttons, 1) == 1);
			const FRumble First = Run.Game->Shaking()[1];
			Run.Step(5);
			CHECK(Run.Game->Shaking()[1].Large < First.Large);
			Run.Step(60);
			CHECK(Run.Game->Shaking() == FRumbles{});
			Host.Chosen.bVibration = false;
			CHECK_FALSE(WhoseShakes(Run, Buttons, 1));
			Host.Chosen.bVibration = true;
		}
		Tests::FShellRun Run = Begin();
		CHECK_FALSE(WhoseShakes(Run, Keys));
	}
}

TEST_CASE("The first game shakes the controller of whoever is hurt", "[Jazz1][Shell][Shakes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	CheckAlone(Host,
		[&Host]
		{
			Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0});
			REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
			return Run;
		});
}

TEST_CASE("The second game shakes the controller of whoever is hurt", "[Jazz2][Shell][Shakes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	CheckAlone(Host,
		[&Host]
		{
			Jazz2::FStartAt Start;
			Start.Level = "medivo1.j2l";
			Tests::FShellRun Run = Tests::OpenJazz2(Host, Start);
			Tests::EnterLevel(Run);
			return Run;
		});
}

TEST_CASE("Of several players only the one who is hurt feels it", "[Jazz1][Shell][Party][Shakes]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Controllers = 2;
	Jazz1::FStartAt Start{0, 0};
	Start.Party.Count = 2;
	Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, Start);
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	CHECK(WhoseShakes(Run, Buttons, 1) == 1);
}
