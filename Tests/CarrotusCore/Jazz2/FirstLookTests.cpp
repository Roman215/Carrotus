#include "Jazz2/Mods/Look.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Mods/Characters.h"
#include "Support/FirstJazzVisit.h"
#include "Support/Jazz1Game.h"
#include "Support/Jazz2Shell.h"
#include "Support/OwnCharacter.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

/** Characters of the player's own who play like the first game's Jazz, in the second. */
namespace
{
	/** Pink is painted from head to foot and leaps without a sound, Plain has nothing but a name. */
	void WriteBoth(const Tests::FScratchFolder& Files)
	{
		Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::FirstJazz);
		Tests::WritePink(Files, Tests::OpenJazz1(EEdition::Jazz1), "Pink");
		Tests::WriteSilence(Files, "Pink", "JUMPA11");
		Tests::WriteCharacter(Files, "Plain", Mods::EPlaysLike::FirstJazz);
	}

	/** The part of the display's rows above the panel of either game. */
	constexpr double FromPanel = 0.92;

	std::ptrdiff_t PinkPixels(Tests::FShellRun& Run, double FromRow = 0.0)
	{
		const FColourRaster Shown = Run.OnDisplay();
		return std::count_if(Shown.Pixels.begin() + static_cast<std::ptrdiff_t>(Shown.Height * FromRow) * Shown.Width, Shown.Pixels.end(), Tests::IsPink);
	}

	/** A level that somebody comes into from the first game's menus. */
	Tests::FShellRun Visit(Tests::FMadeUpHost& Host, std::string Who)
	{
		Tests::FShellRun Run = Tests::Enter(Host, {EEdition::Jazz2, false, FVisit{EEdition::Jazz1, "monk.j2e", 1, {FVisitor(EVisitor::FirstJazz, std::move(Who))}}});
		Tests::EnterLevel(Run);
		Run.Step(200);
		return Run;
	}
}

TEST_CASE("In the second game, too, who plays like the first one's Jazz plays as he does and is seen and heard as themselves", "[Jazz1][Jazz2][FirstJazz][Mods]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FScratchFolder Files("FirstLook");
	WriteBoth(Files);
	const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	TResult<FFirstJazz> Read = OpenFirstJazz(*Tests::PlayerGames().Find(EEdition::Jazz1), Game.Animations, FFirstJazz::FirstColour, Cast.Get(Cast.NumberOf("Pink")));
	REQUIRE(Read);
	CHECK(Read->JumpSound == Jazz->JumpSound);
	CHECK(Read->Set.Samples.size() == Jazz->Set.Samples.size());
	FLook Own = LookOf(std::make_shared<const FFirstJazz>(std::move(Read.Value())));
	Own.FirstSample = 5000;
	const std::vector<FSample> Samples = Own.Samples();
	const auto Look = std::make_shared<const FLook>(std::move(Own));
	const int32 Leap = Look->SampleFor(Jazz->JumpSound).value();
	CHECK(std::ranges::all_of(Samples[static_cast<std::size_t>(Leap - Look->FirstSample)].Values, [](int16 Value) { return Value == 0; }));

	const FPlayWorld Plain = Tests::LevelWith(Game, "castle1", Jazz);
	FPlayWorld Dressed = Plain;
	Dressed.Looks = {Look};
	Dressed.Wears[0] = 1;
	Dressed.Bank.AddLook(1, Character::FirstJazz, Look->Sets.front().Shown);
	Tests::FSecondVisit His(Plain, Character::FirstJazz);
	Tests::FSecondVisit Theirs(Dressed, Character::FirstJazz);
	constexpr std::size_t Steps = 4000;
	int32 Seen = 0;
	int32 Leaps = 0;
	for (const FPlayerInput& Input : Tests::HeldKeys(7, Steps))
	{
		His.Step(Input);
		Theirs.Step(Input);
		REQUIRE((His.Player().X == Theirs.Player().X && His.Player().Y == Theirs.Player().Y && His.Player().Frame == Theirs.Player().Frame));
		Seen += static_cast<int32>(std::ranges::count_if(Theirs.Output.Pictures, [&](const auto& Picture) { return Dressed.Bank.LookOf(Picture.Frame) == 1; }));
		REQUIRE(His.Output.Sounds.size() == Theirs.Output.Sounds.size());
		for (std::size_t Index = 0; Index < His.Output.Sounds.size(); ++Index)
		{
			if (His.Output.Sounds[Index].Kind == FSoundOrder::EKind::Starts && His.Output.Sounds[Index].Sample == Jazz->JumpSound)
			{
				REQUIRE(Theirs.Output.Sounds[Index].Sample == Leap);
				++Leaps;
			}
		}
	}
	CHECK(Seen > 1000);
	CHECK(Leaps > 5);
}

TEST_CASE("Who plays like the first game's Jazz is chosen in the second game's menus and saved with a game", "[Jazz1][Jazz2][FirstJazz][Shell][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("FirstLookMenus");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
	Tests::GoToMainPage(Run);
	// A new game, alone, in the first episode, and behind the rabbits of both games.
	Run.Tap("Enter", 60);
	Run.Tap("Enter", 80);
	Run.Tap("Enter", 80);
	Tests::Tap(Run, "Right", 4, 80);
	CHECK(PinkPixels(Run) > 500);
	Run.Tap("Enter", 80);
	CHECK(PinkPixels(Run) > 500);
	Run.Tap("Enter", 80);
	Tests::EnterLevel(Run);
	Run.Step(200);
	CHECK(PinkPixels(Run) > 300);
	// The face beside the lives.
	CHECK(PinkPixels(Run, FromPanel) > 100);
	Run.Tap("F6", 20);
	Run.Tap("Enter");
	Run.Tap("Enter", 20);
	const auto Kept = Host.Files.find("SAVEGAME.000");
	REQUIRE(Kept != Host.Files.end());
	const TResult<FSavedLevel> Saved = ReadSavedLevel(Kept->second);
	REQUIRE(Saved);
	CHECK(Saved->Own == std::vector<std::string>{"Pink"});
	CHECK(Saved->Players.front().Character == Character::FirstJazz);

	// Without the first game nobody can play like its Jazz: the second's takes their place.
	const bool bHasFirstGame = GENERATE(true, false);
	if (!bHasFirstGame)
	{
		std::erase_if(Host.Lent, [](const FInstalledEdition& Each) { return Each.Edition == EEdition::Jazz1; });
	}
	Tests::FShellRun Later = Tests::OpenJazz2(Host, FStartAt{.Level = "castle1.j2l"});
	Tests::EnterLevel(Later);
	Later.Step(50);
	Later.Tap("F5", 20);
	Later.Tap("Enter", 5);
	Tests::EnterLevel(Later);
	Later.Step(20);
	CHECK((PinkPixels(Later) > 300) == bHasFirstGame);
	CHECK_FALSE(Later.Game->Failure());
}

TEST_CASE("Who plays like the first game's Jazz comes along on visits, with a face on the first one's panel", "[Jazz1][Jazz2][FirstJazz][Shell][Visit][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("FirstLookVisits");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	Tests::FShellRun Pink = Visit(Host, "Pink");
	CHECK(PinkPixels(Pink) > 300);
	CHECK(PinkPixels(Pink, FromPanel) > 100);
	Tests::FShellRun Plain = Visit(Host, "Plain");
	CHECK(PinkPixels(Plain) == 0);
	CHECK_FALSE(Pink.Game->Failure());
	CHECK_FALSE(Plain.Game->Failure());
	Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	Tests::FShellRun Back = Tests::Enter(Host, {EEdition::Jazz1, false, FVisit{EEdition::Jazz2, "0", 1, {FVisitor(EVisitor::FirstJazz, "Pink")}}});
	REQUIRE(Tests::WaitFor(Back, [&] { return Back.Game->IsPlaying(); }, 1500));
	Back.Step(100);
	CHECK(PinkPixels(Back) > 300);
}

TEST_CASE("One of several who plays like the first game's Jazz wears what they chose where nothing of their own is", "[Jazz1][Jazz2][FirstJazz][Shell][Party][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("FirstLookParty");
	WriteBoth(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz2);
	Host.Player = Files.Path;
	Host.Controllers = 2;
	Host.Chosen.SecondGame.PlayerCount = 2;
	const auto PageOf = [&](std::string Own, uint32 Colours) {
		for (FLocalPlayer& Player : Host.Chosen.SecondGame.Players)
		{
			Player.Name = "Somebody";
			Player.Rabbit = FLocalPlayer::FirstJazz;
			Player.Own = Own;
			Player.Colours = Colours;
		}
		Tests::FShellRun Run = Tests::OpenJazz2(Host, FStartAt{});
		Tests::GoToMainPage(Run);
		Run.Tap("Enter", 60);
		Run.Tap("Down");
		// How many there are, and then all of them.
		Tests::Tap(Run, "Enter", 3, 60);
		return Run.OnDisplay().Pixels;
	};
	constexpr uint32 Usual = 0x28201810;
	constexpr uint32 Other = 0x10203040;
	CHECK(std::ranges::count_if(PageOf("Pink", Other), Tests::IsPink) > 1000);
	const std::vector<FColour> Jazz = PageOf("", Other);
	const bool bSameWithName = PageOf("Plain", Other) == Jazz;
	const bool bSameInUsual = PageOf("Plain", Usual) == Jazz;
	CHECK(bSameWithName);
	CHECK_FALSE(bSameInUsual);
}
