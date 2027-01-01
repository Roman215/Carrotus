#include "Support/FirstShell.h"
#include "Support/GuestVisit.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	/** A little longer than a second is, by the level's clock and by the shell's. */
	constexpr int32 Second = 70;

	/** Jazz alone in a level that ends for those who are too slow, with little time left. */
	Tests::FGuestLevel OpenLate(const Tests::FJazz1Game& Game, EDifficulty Difficulty, int16 SecondsLeft, bool bEndless)
	{
		Tests::FGuestLevel Level(Game, 0, 1, nullptr);
		Level.World.Value().bEndlessTime = bEndless;
		Level.State->Difficulty = Difficulty;
		Level.StepAlone(0, 200);
		Level.State->SecondsLeft = SecondsLeft;
		return Level;
	}
}

TEST_CASE("Without an end to a level's time nobody dies of it", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EDifficulty Difficulty : {EDifficulty::Easy, EDifficulty::Medium, EDifficulty::Hard, EDifficulty::Turbo})
	{
		CAPTURE(static_cast<int32>(Difficulty));
		const bool bIsHard = Difficulty >= EDifficulty::Hard;
		Tests::FGuestLevel Usual = OpenLate(Game, Difficulty, 3, false);
		Usual.StepAlone(0, Second);
		CHECK((Usual.State->Message.Text == EMessage::SecondsLeft) == bIsHard);
		Usual.StepAlone(0, 2 * Second + 10);
		CHECK((Usual.Player().Dying != 0) == bIsHard);

		Tests::FGuestLevel Endless = OpenLate(Game, Difficulty, 3, true);
		for (int32 Step = 0; Step < 20 * Second; ++Step)
		{
			Endless.StepAlone();
			REQUIRE(Endless.Player().Dying == 0);
			REQUIRE(Endless.State->Message.Text != EMessage::SecondsLeft);
		}
		CHECK(Endless.State->SecondsLeft == 0);
		CHECK(Endless.Player().Lives == Usual.Player().Lives);
	}
}

TEST_CASE("The last minute's words go when the time has no end any more", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	Tests::FGuestLevel Level = OpenLate(Game, EDifficulty::Hard, 30, false);
	Level.StepAlone(0, 5);
	REQUIRE(Level.State->Message.Text == EMessage::SecondsLeft);
	REQUIRE(Level.State->Message.Y > FMessage::Gone);
	Level.World.Value().bEndlessTime = true;
	Level.StepAlone();
	CHECK(Level.State->Message.Y == FMessage::Gone);
	// And they are there again when it has.
	Level.World.Value().bEndlessTime = false;
	Level.StepAlone();
	CHECK(Level.State->Message.Y > FMessage::Gone);
}

TEST_CASE("Until it stops the clock still counts for the time bonus", "[Jazz1]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	Tests::FGuestLevel Usual = OpenLate(Game, EDifficulty::Medium, 400, false);
	Tests::FGuestLevel Endless = OpenLate(Game, EDifficulty::Medium, 400, true);
	Usual.StepAlone(0, 10 * Second);
	Endless.StepAlone(0, 10 * Second);
	CHECK(Usual.State->SecondsLeft < 400);
	CHECK(Usual.State->SecondsLeft == Endless.State->SecondsLeft);
	CHECK(Endless.State->Panel.bEndlessTime);
	CHECK_FALSE(Usual.State->Panel.bEndlessTime);
}

TEST_CASE("The setting reaches a level that is being played, and no recording", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	constexpr FBox Clock{108, 0, 40, 14};
	const auto Changes = [](Tests::FShellRun& Run)
	{
		// The panel is as wide as the original's picture and stands in the middle, on the lowest rows.
		const auto Look = [&Run]
		{
			const FRaster Seen = Run.Picture();
			std::vector<uint8> Pixels;
			for (int32 Y = Seen.Height - 33 + Clock.Y; Y < Seen.Height - 33 + Clock.Y + Clock.Height; ++Y)
			{
				const int32 Left = (Seen.Width - PictureWidth) / 2 + Clock.X;
				Pixels.insert(Pixels.end(), Seen.Numbers.begin() + Y * Seen.Width + Left, Seen.Numbers.begin() + Y * Seen.Width + Left + Clock.Width);
			}
			return Pixels;
		};
		const std::vector<uint8> Before = Look();
		Run.Step(Second + Second / 2);
		return Look() != Before;
	};
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, FStartAt{0, 1, EDifficulty::Hard});
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&Run] { return Run.Game->IsPlaying(); }));
	Run.Step(100);
	CHECK(Changes(Run));
	// The menu in play, its last line but one; there the last but one again; and there the fourth from the end.
	const auto Take = [&Run](int32 LinesFromEnd)
	{
		Run.Step(Tests::FirstShell::WindowOpens);
		for (int32 Line = 0; Line < LinesFromEnd; ++Line)
		{
			Run.Tap("Up", 20);
		}
		Run.Tap("Enter", 20);
	};
	Run.Tap("Escape");
	Take(2);
	Take(2);
	Take(3);
	CHECK(Host.Chosen.Rules.bEndlessLevelTime);
	Run.Tap("Escape", Tests::FirstShell::WindowOpens);
	Run.Tap("Escape", Tests::FirstShell::WindowOpens);
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&Run] { return Run.Game->IsPlaying(); }));
	Run.Step(5);
	CHECK_FALSE(Changes(Run));

	Tests::FShellRun Recorded = Tests::FirstShell::Open(EEdition::Jazz1, Host);
	Tests::FirstShell::GoToMenu(Recorded);
	REQUIRE(Tests::FirstShell::WaitFor(Recorded, [&Recorded] { return Recorded.Game->IsPlaying() && Tests::FirstShell::ShowsLevel(Recorded); }, 12000));
	Recorded.Step(100);
	CHECK(Changes(Recorded));
}
