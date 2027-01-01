#include "Guests/DifficultyPictures.h"
#include "Guests/OpenSecondHud.h"
#include "Jazz1/Formats/SavedGame.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Mods/HeroLook.h"
#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Support/FirstShell.h"
#include "Support/OwnCharacter.h"
#include "Support/PlayerGames.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <span>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	/** Pink is painted from head to foot and leaps without a sound. */
	void WritePinkJazz(const Tests::FScratchFolder& Files)
	{
		Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::FirstJazz);
		Tests::WritePink(Files, Tests::OpenJazz1(EEdition::Jazz1), "Pink");
		Tests::WriteSilence(Files, "Pink", "JUMPA11");
	}

	std::ptrdiff_t PinkIn(std::span<const FColour> Pixels) { return std::ranges::count_if(Pixels, Tests::IsPink); }

	/** So many pixels of the display are pink. */
	std::ptrdiff_t PinkPixels(Tests::FShellRun& Run) { return PinkIn(Run.OnDisplay().Pixels); }

	void WaitForPlay(Tests::FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(100);
	}

	/** One who has the first game alone. */
	Tests::FMadeUpHost Alone(const Tests::FScratchFolder& Files)
	{
		Tests::FMadeUpHost Host;
		Host.Player = Files.Path;
		Host.Chosen.Sound.MusicVolume = 0;
		return Host;
	}

	FStartAt StartOf(std::string Own)
	{
		FStartAt Start{0, 0};
		Start.Party.Own[0] = std::move(Own);
		return Start;
	}

	/** A level is never without a sound, but Jazz's own are far louder. */
	constexpr int32 Quiet = 500;

	/** How loud it is while a key is tapped, after all that was heard before. */
	int32 LoudnessOf(Tests::FShellRun& Run, std::string_view Key)
	{
		Run.Loudness(3);
		Run.Tap(Key, 8);
		return Run.Loudness();
	}
}

TEST_CASE("Who plays like the first game's Jazz is chosen, seen and saved without the second game", "[Jazz1][Shell][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("PinkJazz");
	WritePinkJazz(Files);
	Tests::FMadeUpHost Host = Alone(Files);
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host);
	GoToMenu(Run);
	Run.Tap("Enter", 60);
	// Right behind Jazz, for nobody else is there.
	Run.Tap("Down", 20);
	Run.Tap("Enter", 100);
	// Their figure stands beside the choice.
	CHECK(PinkPixels(Run) > 500);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	CHECK(PinkPixels(Run) > 300);
	Run.Tap("F6", 40);
	Run.Tap("Enter");
	Run.Tap("Enter", 50);
	const TResult<FSavedGame> Saved = ReadSavedGame(Host.Files.at("SAVE.0"));
	REQUIRE(Saved);
	CHECK(Saved->Party.Of(0) == EHero::Jazz);
	CHECK(Saved->Party.Own[0] == "Pink");
	CHECK(Saved->Name == "PINK DIAMONDUS 1");

	const bool bIsThere = GENERATE(true, false);
	if (!bIsThere)
	{
		Host.Player.clear();
	}
	Tests::FShellRun Later = Open(EEdition::Jazz1, Host, FStartAt{0, 0});
	WaitForPlay(Later);
	CHECK(PinkPixels(Later) == 0);
	Later.Tap("F5", 40);
	Later.Tap("Enter", 100);
	WaitForPlay(Later);
	CHECK((PinkPixels(Later) > 300) == bIsThere);
	CHECK_FALSE(Later.Game->Failure());
}

TEST_CASE("Who plays like the first game's Jazz is heard as themselves in levels and bonus stages", "[Jazz1][Shell][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("PinkJazzHeard");
	WritePinkJazz(Files);
	Tests::FMadeUpHost Host = Alone(Files);
	const bool bIsPink = GENERATE(false, true);
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, StartOf(bIsPink ? "Pink" : ""));
	WaitForPlay(Run);
	Run.Step(100);
	CHECK((LoudnessOf(Run, "LeftAlt") < Quiet) == bIsPink);
	Run.Step(100);
	// What the character does not bring is heard as ever.
	CHECK(LoudnessOf(Run, "SpaceBar") > 1000);

	FStartAt Start = EarnsStage;
	Start.Party.Own = StartOf(bIsPink ? "Pink" : "").Party.Own;
	Tests::FShellRun InStage = Open(EEdition::Jazz1, Host, Start);
	EarnBonusStage(InStage, Folder);
	InStage.Step(150);
	CHECK((PinkPixels(InStage) > 300) == bIsPink);
	CHECK((LoudnessOf(InStage, "LeftAlt") < Quiet) == bIsPink);
}

TEST_CASE("In a party each is seen as themselves by all, and panel and signs are for who looks at them", "[Jazz1][Shell][Party][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("PinkJazzParty");
	WritePinkJazz(Files);
	Tests::FMadeUpHost Host = Alone(Files);
	Host.Controllers = 2;
	const bool bHasSecondGame = GENERATE(false, true);
	FStartAt Start = StartOf("Pink");
	Start.Party.Count = 2;
	if (bHasSecondGame)
	{
		if (!Tests::HasAllGames())
		{
			SKIP("not all games were found");
		}
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz2), *Tests::PlayerGames().Find(EEdition::Jazz1)};
		Start.Party.Heroes[1] = EHero::Lori;
	}
	Tests::FShellRun Run = Open(EEdition::Jazz1, Host, Start);
	Run.Game->SetArea({1920, 1080});
	WaitForPlay(Run);
	// Both start in one place, so that both views show both, one above the other. Only the first has the face on its panel.
	const std::vector<FColour> Shown = Run.OnDisplay().Pixels;
	const std::ptrdiff_t InFirst = PinkIn(std::span(Shown).first(Shown.size() / 2));
	const std::ptrdiff_t InSecond = PinkIn(std::span(Shown).last(Shown.size() / 2));
	CHECK(InSecond > 200);
	CHECK(InFirst > InSecond + 100);
	CHECK(LoudnessOf(Run, "LeftAlt") < Quiet);
}

TEST_CASE("Who plays like the first game's Jazz stays themselves with the second's moves, weapons and panel", "[Jazz1][Jazz2][Guests][Shell][Mods]")
{
	if (!Tests::HasAllGames())
	{
		SKIP("not all games were found");
	}
	const Tests::FScratchFolder Files("PinkJazzStyle");
	WritePinkJazz(Files);
	Tests::FMadeUpHost Host = Tests::HostOf(EEdition::Jazz1);
	Host.Player = Files.Path;
	const bool bIsPink = GENERATE(true, false);
	const auto PinkNow = [&] {
		Tests::FShellRun Run = Open(EEdition::Jazz1, Host, StartOf(bIsPink ? "Pink" : ""));
		WaitForPlay(Run);
		CHECK_FALSE(Run.Game->Failure());
		return PinkPixels(Run);
	};
	const std::ptrdiff_t AtHome = PinkNow();
	CHECK((AtHome > 300) == bIsPink);
	Host.Chosen.Display.FirstHud = EHud::SecondGame;
	const std::ptrdiff_t WithHud = PinkNow();
	CHECK((WithHud > 300) == bIsPink);
	Host.Chosen.Display.FirstHud = EHud::FirstGame;
	Host.Chosen.Styles.ArmsInFirstGame = EPlayStyle::SecondGame;
	CHECK((PinkNow() > 300) == bIsPink);
	Host.Chosen.Styles.InFirstGame = EPlayStyle::SecondGame;
	CHECK((PinkNow() > 300) == bIsPink);
}

TEST_CASE("The short edition of the first game has who plays like its Jazz too, with or without the long one", "[Jazz1][Shell][Mods]")
{
	CARROTUS_REQUIRE_EDITION(LongFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
	const Tests::FScratchFolder Files("PinkJazzShort");
	WritePinkJazz(Files);
	Tests::FMadeUpHost Host = Alone(Files);
	if (GENERATE(false, true))
	{
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1)};
	}
	Tests::FShellRun Run = Open(EEdition::HolidayHare95, Host);
	GoToMenu(Run);
	Run.Tap("Enter", 60);
	Run.Tap("Down", 20);
	Run.Tap("Enter", 100);
	CHECK(PinkPixels(Run) > 500);
	Run.Tap("Enter", 100);
	Run.Tap("Enter");
	WaitForPlay(Run);
	CHECK(PinkPixels(Run) > 300);
	CHECK_FALSE(Run.Game->Failure());
}

TEST_CASE("A character's page for the difficulties is shown whole, and its figure where it has none", "[Jazz1][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Tests::FScratchFolder Files("PinkJazzPage");
	Tests::WriteCharacter(Files, "Pink", Mods::EPlaysLike::FirstJazz);
	const auto Read = [&] {
		const Mods::FCast Cast = Mods::FCast::Find(Files.Path, {});
		REQUIRE(Cast.Count() == 1);
		const TResult<FHeroLook> Look = ReadHeroLook(Folder, *Cast.Get(1)->Files);
		REQUIRE(Look);
		CHECK(Cast.Get(1)->Files->Notes().empty());
		return Look.Value();
	};
	CHECK_FALSE(Read().Difficulties);
	CHECK(Read().Sprites.empty());

	TResult<FMenuPictures> Menu = LoadMenuPictures(Folder);
	REQUIRE(Menu);
	const FMenuPictures Own = Menu.Value();
	FPictureList Pictures = PicturesOf(Menu.Value(), Own);
	const auto Page = std::ranges::find(Pictures, "menu/difficulties", &Mods::FGamePicture::Name);
	REQUIRE(Page != Pictures.end());
	// A gradient of more colours than any page of the game's has.
	for (std::size_t Number = 100; Number < 200; ++Number)
	{
		Page->OwnColours[Number] = {static_cast<uint8>(Number), 0, 252};
	}
	for (std::size_t Place = 0; Place < Page->Pixels.size(); ++Place)
	{
		Page->Pixels[Place] = static_cast<int16>(100 + Place / FMenuPictures::PageWidth % 100);
	}
	Files.Write("Characters/Pink/pictures/menu/difficulties.png", Tests::TextOf(Mods::WriteFile(*Page)));
	const FHeroLook Look = Read();
	REQUIRE(Look.Difficulties);
	CHECK(Look.Difficulties->Wider == 0);
	const std::vector<uint8>& Shown = Look.Difficulties->Page;
	REQUIRE(Shown.size() == Page->Pixels.size());
	for (std::size_t Place = 0; Place < Shown.size(); Place += 7)
	{
		const FColour& Colour = Look.Difficulties->Colours[Shown[Place]];
		REQUIRE(Colour[2] == 63);
		REQUIRE(std::abs(Colour[0] * 4 - Page->OwnColours[static_cast<std::size_t>(Page->Pixels[Place])][0]) <= 4);
	}
}
