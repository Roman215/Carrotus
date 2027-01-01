#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Support/FirstShell.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <vector>

using namespace Carrotus;

namespace
{
	constexpr std::string_view Back = "Gamepad_FaceButton_Right";
	constexpr std::string_view Choose = "Gamepad_FaceButton_Bottom";
	constexpr std::string_view Menu = "Gamepad_Special_Right";

	/** A button goes down and stays there, and Unreal presses it again and again. */
	void Hold(Tests::FShellRun& Run, std::string_view Button, int32 Steps)
	{
		constexpr int32 FirstAfter = 14;
		constexpr int32 Every = 7;
		Run.Press(Button);
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			if (Step >= FirstAfter && Step % Every == 0)
			{
				Run.Repeat(Button);
			}
			Run.Step();
		}
		Run.Release(Button);
	}

	/** A level of either game, with somebody who has every weapon in it. */
	Tests::FShellRun OpenLevel(bool bFirst, Tests::FMadeUpHost& Host)
	{
		for (int32 Arm = 0; Arm < ArmCount; ++Arm)
		{
			Host.Chosen.Styles.EndlessInFirstGame.Turn(static_cast<EArm>(Arm));
			Host.Chosen.Styles.EndlessInSecondGame.Turn(static_cast<EArm>(Arm));
		}
		Host.Chosen.Finished = {true, true};
		Tests::FShellRun Run = bFirst ? Tests::FirstShell::Open(EEdition::Jazz1, Host, Jazz1::FStartAt{0, 0})
									  : Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
		REQUIRE(Tests::FirstShell::WaitFor(Run, [&Run] { return Run.Game->IsPlaying(); }));
		Run.Step(200);
		return Run;
	}

	struct FPlace
	{
		int32 Image;
		int32 X;
		int32 Y;
		int32 SourceX;
		int32 SourceY;

		bool operator==(const FPlace&) const = default;
	};

	/** What stands where on the display. */
	std::vector<FPlace> PlacesOf(const Tests::FShellRun& Run)
	{
		std::vector<FPlace> Places;
		for (const FFrameItem& Item : Run.Game->Latest().Items)
		{
			Places.push_back({Item.Image, Item.X, Item.Y, Item.Source.X, Item.Source.Y});
		}
		return Places;
	}
}

TEST_CASE("The button that leads out of a page leads out of no other while it is held", "[Jazz1][Jazz2][Shell][Input]")
{
	const bool bFirst = GENERATE(true, false);
	CARROTUS_REQUIRE_EDITION(Folder, bFirst ? EEdition::Jazz1 : EEdition::Jazz2);
	CAPTURE(bFirst);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = bFirst ? Tests::FirstShell::Open(EEdition::Jazz1, Host) : Tests::OpenJazz2(Host);
	if (bFirst)
	{
		Tests::FirstShell::GoToMenu(Run);
	}
	else
	{
		// Out of all the films.
		Run.Step(200);
		Run.Tap("Escape", 8);
		Run.Tap("Escape", 100);
		Tests::GoToMainPage(Run);
	}
	constexpr int32 ToOptions = 3;
	for (int32 Line = 0; Line < ToOptions; ++Line)
	{
		Run.Tap("Gamepad_DPad_Down", 30);
	}
	Run.Tap(Choose, 100);
	Hold(Run, Back, 200);
	Run.Step(400);
	// Into the options again and to their first page. Where the game is being left, this would end it.
	Run.Tap(Choose, 400);
	Run.Tap(Choose, 400);
	CHECK_FALSE(Run.Game->IsOver());
	// Pressed three times it does lead out of the game, or to the line that does.
	for (int32 Press = 0; Press < 3; ++Press)
	{
		Run.Tap(Back, 400);
	}
	for (int32 Page = 0; Page < 4 && !Run.Game->IsOver(); ++Page)
	{
		Run.Tap(Choose, 400);
	}
	CHECK(Run.Game->IsOver());
}

TEST_CASE("What closes a level's menu does nothing in the level before it is pressed again", "[Jazz1][Jazz2][Shell][Input]")
{
	const bool bFirst = GENERATE(true, false);
	const std::string_view Closes = GENERATE(Back, Choose);
	CARROTUS_REQUIRE_EDITION(Folder, bFirst ? EEdition::Jazz1 : EEdition::Jazz2);
	CAPTURE(bFirst, Closes);
	constexpr int32 Before = 60;
	constexpr int32 After = 150;
	const auto Close = [&](std::string_view Button, bool bAgain)
	{
		Tests::FMadeUpHost Host;
		Tests::FShellRun Run = OpenLevel(bFirst, Host);
		Run.Tap(Menu, Before);
		if (!bFirst)
		{
			// The first game's menu begins with a line that goes on, the second's has a question that can be answered with no.
			Run.Tap("Up");
			Run.Tap("Enter");
		}
		REQUIRE_FALSE(Run.Game->IsPlaying());
		Hold(Run, Button, After);
		REQUIRE(Run.Game->IsPlaying());
		Run.Step(5);
		if (bAgain)
		{
			Run.Tap(Button, 5);
		}
		else
		{
			Run.Step(5);
		}
		return PlacesOf(Run);
	};
	// The keyboard's Escape does nothing but close it.
	const std::vector<FPlace> Expected = Close("Escape", false);
	const bool bDoesNothing = Close(Closes, false) == Expected;
	const bool bCountsAgain = Close(Closes, true) != Expected;
	CHECK(bDoesNothing);
	CHECK(bCountsAgain);
}
