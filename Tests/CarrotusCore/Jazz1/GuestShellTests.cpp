#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Shell/Shell.h"
#include "Shell/GameShell.h"
#include "Support/PlayerGames.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

TEST_CASE("A character is selected where the second game is there, and saved with a game", "[Jazz1][Jazz2][Guests][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 LongWait = 1500;
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz2)};
	const auto Open = [&Host]
	{
		TResult<std::unique_ptr<IGameShell>> Shell = FShell::Open(*Tests::PlayerGames().Find(EEdition::Jazz1), Host);
		REQUIRE(Shell);
		Tests::FShellRun Run(std::move(Shell.Value()), Host);
		Run.Step(100);
		Run.Tap("Escape", 100);
		return Run;
	};
	const auto WaitForPlay = [](Tests::FShellRun& Run)
	{
		for (int32 Step = 0; Step < LongWait && !Run.Game->IsPlaying(); ++Step)
		{
			Run.Step();
		}
		return Run.Game->IsPlaying();
	};
	const auto IsGuestSeen = [](const Tests::FShellRun& Run)
	{ return std::ranges::any_of(Run.Game->Latest().Items, [](const FFrameItem& Item) { return Item.Ink.Colours == 1; }); };

	Tests::FShellRun Run = Open();
	Run.Tap("Enter", 60);
	Run.Tap("Down", 20);
	Run.Tap("Down", 20);
	Run.Tap("Enter", 100);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	REQUIRE(WaitForPlay(Run));
	Run.Step(100);
	CHECK(IsGuestSeen(Run));
	Run.Tap("F6", 40);
	Run.Tap("Enter");
	Run.Type("Spaz");
	Run.Step(20);
	Run.Tap("Enter", 50);
	REQUIRE(Host.Files.contains("SAVE.0"));
	const TResult<FSavedGame> Saved = ReadSavedGame(Host.Files.at("SAVE.0"));
	REQUIRE(Saved);
	CHECK(Saved->Party == FParty(EHero::Spaz));

	const auto LoadIt = [&]
	{
		Tests::FShellRun Later = Open();
		Later.Tap("Down", 20);
		Later.Tap("Enter", 60);
		Later.Tap("Enter");
		REQUIRE(WaitForPlay(Later));
		Later.Step(100);
		return IsGuestSeen(Later);
	};
	CHECK(LoadIt());
	// Without the second game it is Jazz who goes on.
	Host.Lent.clear();
	CHECK_FALSE(LoadIt());
}

TEST_CASE("The play style is for who has beaten both games, and changes in the middle of a level", "[Jazz1][Jazz2][Guests][Shell][Style]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	TResult<std::unique_ptr<IGameShell>> Shell = FShell::Open(*Tests::PlayerGames().Find(EEdition::Jazz1), Host, FStartAt{0, 0});
	REQUIRE(Shell);
	Tests::FShellRun Run(std::move(Shell.Value()), Host);
	Run.Step(200);
	REQUIRE(Run.Game->IsPlaying());
	const auto HasGuest = [&Run] { return !Run.Game->Latest().WholeSets.empty(); };
	CHECK_FALSE(HasGuest());
	/** A line of the options, and one of the page that it opens. */
	const auto TurnLine = [&Run](int32 Number, std::optional<int32> Inside = {})
	{
		Run.Tap("Escape", 60);
		Run.Tap("Up", 20);
		Run.Tap("Up", 20);
		Run.Tap("Enter", 60);
		for (int32 Line = 0; Line < Number; ++Line)
		{
			Run.Tap("Down", 20);
		}
		Run.Tap("Enter", 30);
		if (Inside)
		{
			for (int32 Line = 0; Line < *Inside; ++Line)
			{
				Run.Tap("Down", 20);
			}
			Run.Tap("Enter", 30);
			Run.Tap("Escape", 30);
		}
		Run.Tap("Escape", 60);
		Run.Step(60);
		REQUIRE(Run.Game->IsPlaying());
	};
	const auto TurnStyle = [&TurnLine] { TurnLine(3); };
	const auto TurnWeapons = [&TurnLine] { TurnLine(4, 0); };
	TurnStyle();
	TurnLine(4);
	CHECK(Host.Chosen.Styles == FPlayStyles{});
	CHECK_FALSE(HasGuest());
	Host.Chosen.Finished = {true, true};
	const uint32 SheetBefore = Run.Game->SheetNumber();
	TurnStyle();
	CHECK(Host.Chosen.Styles.InFirstGame == EPlayStyle::SecondGame);
	CHECK(HasGuest());
	CHECK(Run.Game->SheetNumber() != SheetBefore);
	CHECK(Run.Brightness() > 0.3);
	TurnStyle();
	CHECK(Host.Chosen.Styles == FPlayStyles{});
	CHECK_FALSE(HasGuest());
	// Jazz stays the first game's, but somebody has to carry the second one's weapons.
	TurnWeapons();
	CHECK(Host.Chosen.Styles.ArmsInFirstGame == EPlayStyle::SecondGame);
	CHECK(HasGuest());
	TurnWeapons();
	CHECK(Host.Chosen.Styles == FPlayStyles{});
	CHECK_FALSE(HasGuest());
	// The first of the weapons.
	TurnLine(4, 1);
	FPlayStyles Burning;
	Burning.EndlessInFirstGame.Turn(EArm::Toaster);
	CHECK(Host.Chosen.Styles == Burning);
	CHECK_FALSE(HasGuest());
}
