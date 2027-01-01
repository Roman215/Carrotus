#include "Support/FirstShell.h"

#include <catch_amalgamated.hpp>

#include <array>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

TEST_CASE("A bonus stage earned in a level follows its end sign, and is run through by whoever played the level", "[Jazz1][Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Jazz1::EHero Hero = GENERATE(Jazz1::EHero::Jazz, Jazz1::EHero::Lori);
	CAPTURE(static_cast<int32>(Hero));
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Jazz1::FStartAt{EarnsStage.World, EarnsStage.Level, Jazz1::EDifficulty::Medium, Hero});
	EarnBonusStage(Run, Folder);
	Run.Step(100);
	CHECK(IsGuestInStage(Run) == (Hero != Jazz1::EHero::Jazz));
}

TEST_CASE("Smooth art shows a bonus stage as it is, only finer", "[Jazz1][Shell]")
{
	constexpr FDisplaySize Narrow{1280, 960};
	constexpr FDisplaySize Wide{2560, 720};
	constexpr std::size_t FirstRowOfGround = 116;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost PlainHost;
	Tests::FMadeUpHost FineHost;
	FineHost.Chosen.Display.Art = EPictureArt::Smooth;
	Tests::FShellRun Plain = Open(EEdition::Jazz1, PlainHost, EarnsStage);
	Tests::FShellRun Fine = Open(EEdition::Jazz1, FineHost, EarnsStage);
	for (Tests::FShellRun* Run : {&Plain, &Fine})
	{
		Run->Game->SetArea(Narrow);
		EarnBonusStage(*Run, Folder);
		Run->Play("0:+Up 100:+Right 130:-Right", 200);
	}
	REQUIRE(ShowsFineStage(Fine));
	REQUIRE_FALSE(ShowsFineStage(Plain));
	REQUIRE(Plain.StepsDone() == Fine.StepsDone());

	const uint32 SheetBefore = Fine.Game->SheetNumber();
	for (const FDisplaySize& Area : {Narrow, Wide})
	{
		Plain.Game->SetArea(Area);
		Fine.Game->SetArea(Area);
		Plain.Step(20);
		Fine.Step(20);
		CAPTURE(Area.Width);
		const FColourRaster One = Plain.OnDisplay();
		const FColourRaster Other = Fine.OnDisplay();
		REQUIRE(One.Width == Other.Width);
		REQUIRE(One.Height == Other.Height);
		const std::size_t RowsOfPixel = static_cast<std::size_t>(One.Height / Jazz1::PictureHeight);
		const std::size_t Ground = FirstRowOfGround * RowsOfPixel * static_cast<std::size_t>(One.Width);
		std::array<std::size_t, 2> Same{};
		for (std::size_t Pixel = 0; Pixel < One.Pixels.size(); ++Pixel)
		{
			Same[Pixel < Ground ? 0 : 1] += One.Pixels[Pixel] == Other.Pixels[Pixel] ? 1 : 0;
		}
		// Whole things come in finer steps from the sides, and the ground has finer edges.
		CHECK(Same[0] * 100 > Ground * 97);
		CHECK(Same[1] * 100 > (One.Pixels.size() - Ground) * 60);
	}
	CHECK(Fine.Game->SheetNumber() != SheetBefore);

	// Between two steps it is on its way to the later one.
	Fine.Press("Left");
	Fine.Step(10);
	const auto TurnAt = [&](double Alpha)
	{
		Fine.Game->Prepare(Alpha);
		const FFrameFloor& Floor = Fine.Game->Latest().Views.front().Floor;
		return std::atan2(Floor.AsideY, Floor.AsideX);
	};
	const double Before = TurnAt(0.0);
	const double After = TurnAt(1.0);
	CHECK(Before != After);
	CHECK(TurnAt(0.25) == Catch::Approx(Before + (After - Before) / 4));
}

TEST_CASE("Who loses an earned bonus stage may try again, and goes on with the next level when they do not", "[Jazz1][Shell]")
{
	/** More than the time any stage gives. */
	constexpr int32 TimeRunsOut = 70 * 600;
	constexpr int32 LongerThanAnyWay = 3000;

	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FMadeUpHost Host;
	Host.Chosen.Rules.bRetryBonusStages = GENERATE(true, false);
	const bool bIsAsked = Host.Chosen.Rules.bRetryBonusStages;
	CAPTURE(bIsAsked);
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, EarnsStage);
	EarnBonusStage(Run, Folder);
	const auto IsLeft = [&] { return !Run.Game->IsPlaying(); };
	const auto IsInNextLevel = [&] { return Run.Game->IsPlaying() && ShowsLevel(Run); };

	SECTION("One that is given up is not offered again")
	{
		Run.Step(200);
		Run.Tap("Escape", 60);
		Run.Tap("Y");
		REQUIRE(WaitFor(Run, IsLeft));
		CHECK(WaitFor(Run, IsInNextLevel, LongerThanAnyWay));
	}
	SECTION("One whose time has run out is, as often as the player wants")
	{
		REQUIRE(WaitFor(Run, IsLeft, TimeRunsOut));
		if (bIsAsked)
		{
			Run.Step(LongerThanAnyWay);
			REQUIRE(IsLeft());
			Run.Tap("Enter");
			REQUIRE(WaitFor(Run, [&] { return IsInBonusStage(Run); }));
			REQUIRE(WaitFor(Run, IsLeft, TimeRunsOut));
			Run.Step(100);
			Run.Tap("N");
		}
		CHECK(WaitFor(Run, IsInNextLevel, LongerThanAnyWay));
	}
}

TEST_CASE("The episode of bonus stages is run through by the character that was selected", "[Jazz1][Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const bool bIsSpaz = GENERATE(false, true);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	Run.Tap("Enter", 60);
	if (bIsSpaz)
	{
		Run.Tap("Down", 20);
		Run.Tap("Down", 20);
	}
	Run.Tap("Enter", 100);
	Run.Tap("Enter", 200);
	// Before the first episode come the bonus stages.
	Run.Tap("Up", 200);
	Run.Tap("Enter");
	REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	REQUIRE_FALSE(ShowsLevel(Run));
	Run.Step(100);
	CHECK(IsGuestInStage(Run) == bIsSpaz);
}
