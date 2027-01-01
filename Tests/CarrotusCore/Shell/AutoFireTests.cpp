#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Play/Game.h"
#include "Jazz2/Shell/Shell.h"
#include "Support/FirstJazzVisit.h"
#include "Support/GuestRange.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <map>
#include <set>
#include <tuple>
#include <vector>

using namespace Carrotus;

namespace
{
	struct FRate
	{
		EAutoFire Rate;
		/** From one shot to the next; none where a held key fires once. */
		int32 Steps;
	};
	constexpr FRate Rates[]{{EAutoFire::Off, 0}, {EAutoFire::SecondGame, 36}, {EAutoFire::Fast, 16}, {EAutoFire::Rapid, 7}};
	constexpr int32 HeldFor = 150;

	/** The steps between shots, of which none is another than the first one; 0 for a single shot, -1 for none or an uneven fire. */
	int32 RhythmOf(const std::vector<int32>& Shots)
	{
		std::set<int32> Between;
		for (std::size_t Shot = 1; Shot < Shots.size(); ++Shot)
		{
			Between.insert(Shots[Shot] - Shots[Shot - 1]);
		}
		return Shots.empty() || Between.size() > 1 ? -1 : Between.empty() ? 0 : *Between.begin();
	}

	/** With the key held and this weapon in hand all the time. */
	int32 RhythmOfFirst(Tests::FGuestLevel& Level, uint8 Weapon)
	{
		std::vector<int32> Shots;
		Level.State->Player.Ammo[Weapon] = 100;
		for (int32 Step = 0; Step < HeldFor; ++Step)
		{
			Level.State->Player.Weapon = Weapon;
			Level.StepAlone(Jazz1::PlayKey::Fire);
			if (Level.Player().bFiredNow)
			{
				Shots.push_back(Step);
			}
		}
		return RhythmOf(Shots);
	}
}

TEST_CASE("A held key goes on firing in the first game as fast as the player wants it", "[Jazz1][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	constexpr uint8 Tnt = 5;
	constexpr int16 FirstFound = 0x0f;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FRate& Each : Rates)
	{
		for (const uint8 Weapon : {uint8{0}, uint8{1}, uint8{2}, uint8{3}, Tnt})
		{
			for (const bool bFound : {false, true})
			{
				CAPTURE(static_cast<int32>(Each.Rate), Weapon, bFound);
				Tests::FGuestLevel Level(Game, 0, 1, nullptr);
				Level.World.Value().AutoFire = Each.Rate;
				Level.PutAt(Tests::Flat);
				Level.StepAlone(0, 100);
				Level.State->Player.bRapidFire = bFound;
				Level.State->Player.RapidFireWait = FirstFound;
				const int32 Chosen = Weapon == Tnt ? 0 : Each.Steps;
				CHECK(RhythmOfFirst(Level, Weapon) == (bFound ? (Chosen == 0 ? FirstFound + 1 : std::min(Chosen, FirstFound + 1)) : Chosen));
				Level.State->Player.Weapon = Weapon;
				CHECK(Jazz1::FiresWhileHeld(Level.World.Value(), *Level.State, nullptr) == (Weapon != Tnt && (bFound || Chosen != 0)));
			}
		}
	}
}

TEST_CASE("At a level's end a held key hurries nothing", "[Jazz1][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FGuestLevel Level(Tests::OpenJazz1(EEdition::Jazz1), 0, 1, nullptr);
	Level.World.Value().AutoFire = EAutoFire::Rapid;
	Level.PutAt(Tests::Flat);
	Level.StepAlone(0, 100);
	Level.StepAlone(Jazz1::PlayKey::Fire, 3);
	Level.State->End.Phase = Jazz1::EEndPhase::Approach;
	CHECK(RhythmOfFirst(Level, 0) == -1);
	CHECK_FALSE(Jazz1::FiresWhileHeld(Level.World.Value(), *Level.State, nullptr));
}

TEST_CASE("The second game's weapons go on firing in the first by their own rule, or faster", "[Jazz1][Jazz2][Guests][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr uint8 Missile = 2;
	constexpr uint8 Seeker = Jazz1::FirstLentWeapon + 1;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const FRate& Each : Rates)
	{
		for (const uint8 Weapon : {uint8{0}, uint8{1}, Missile, uint8{3}, Seeker})
		{
			CAPTURE(static_cast<int32>(Each.Rate), Weapon);
			Tests::FGuestRange Range(Game, Jazz1::EHero::Spaz, EPlayStyle::SecondGame, Weapon);
			Range.Visit.World.Value().AutoFire = Each.Rate;
			Range.Visit.World.Value().Endless.Turn(EArm::Seeker);
			const int32 OfTheirs = Weapon == Missile || Weapon == Seeker ? 0 : 36;
			CHECK(RhythmOfFirst(Range.Visit, Weapon) == (Each.Rate <= EAutoFire::SecondGame ? OfTheirs : Each.Steps));
		}
	}
}

TEST_CASE("The first game's weapons go on firing in the second as the player wants it, and its own by themselves", "[Jazz1][Jazz2][FirstJazz][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 Missile = 4;
	constexpr int32 Tnt = 6;
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const Jazz2::FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	for (const EPlayStyle Whose : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		Jazz2::FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, Whose);
		for (const FRate& Each : Rates)
		{
			World.AutoFire = Each.Rate;
			for (const int32 Weapon : {0, 1, Missile, 5, Tnt})
			{
				CAPTURE(static_cast<int32>(Whose), static_cast<int32>(Each.Rate), Weapon);
				Tests::FSecondVisit Visit(World, Jazz2::Character::Spaz);
				Visit.Step({}, 150);
				std::vector<int32> Shots;
				for (int32 Step = 0; Step < HeldFor; ++Step)
				{
					Visit.Player().Weapon = Weapon;
					Visit.Player().Ammo[static_cast<std::size_t>(Weapon)] = 1000;
					Visit.Step({.bFire = true});
					if (Visit.Player().SinceFire == 0)
					{
						Shots.push_back(Step);
					}
				}
				const int32 OfItsOwn = Weapon == Missile || Weapon == Tnt ? 0 : 36;
				const int32 Rhythm = Whose == EPlayStyle::SecondGame ? OfItsOwn : Weapon == Tnt ? 0 : Each.Steps;
				CHECK(RhythmOf(Shots) == Rhythm);
				CHECK(Jazz2::FiresWhileHeld(World, Visit.Player()) == (Rhythm != 0));
			}
		}
	}
}

TEST_CASE("Who hangs on a vine or is a frog fires nothing by holding the key", "[Jazz2][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const Jazz2::FPlayWorld World = Tests::LevelWith(Game, "castle1", Tests::InviteFirstJazz(Game), EPlayStyle::SecondGame, EPlayStyle::SecondGame);
	Tests::FSecondVisit Visit(World, Jazz2::Character::Spaz);
	CHECK(Jazz2::FiresWhileHeld(World, Visit.Player()));
	Visit.Player().Swinging = 1;
	CHECK_FALSE(Jazz2::FiresWhileHeld(World, Visit.Player()));
	Visit.Player().Swinging = 0;
	Visit.Player().Character = Jazz2::Character::Frog;
	CHECK_FALSE(Jazz2::FiresWhileHeld(World, Visit.Player()));
}

TEST_CASE("In play the shell tells whether a held key goes on firing", "[Jazz1][Jazz2][Shell][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	const auto Goes = [&Host](TResult<std::unique_ptr<IGameShell>> Shell)
	{
		REQUIRE(Shell);
		Shell.Value()->SetArea({1280, 800});
		Tests::FShellRun Run(std::move(Shell.Value()), Host);
		CHECK_FALSE(Run.Game->FiresWhileHeld());
		Run.Step(500);
		REQUIRE(Run.Game->IsPlaying());
		return Run.Game->FiresWhileHeld();
	};
	CHECK(Goes(Jazz2::FShell::Open(Host.Lent[1], Host, Jazz2::FStartAt{.Level = "castle1.j2l"})));
	CHECK_FALSE(Goes(Jazz1::FShell::Open(Host.Lent[0], Host, Jazz1::FStartAt{0, 0})));
	Host.Chosen.Rules.AutoFire = EAutoFire::SecondGame;
	CHECK(Goes(Jazz1::FShell::Open(Host.Lent[0], Host, Jazz1::FStartAt{0, 0})));
}

TEST_CASE("Who lets the touched fire button stay on has the first game's weapons go on firing with it", "[Jazz1][Shell][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.bTouched = true;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	TResult<std::unique_ptr<IGameShell>> Shell = Jazz1::FShell::Open(Host.Lent[0], Host, Jazz1::FStartAt{0, 0});
	REQUIRE(Shell);
	Tests::FShellRun Run(std::move(Shell.Value()), Host);
	Run.Step(200);
	REQUIRE(Run.Game->IsPlaying());
	// The options are third from the end of the menu in play, and Port Enhancements their sixth line.
	Run.Tap("Escape", 60);
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 60);
	for (int32 Line = 0; Line < 5; ++Line)
	{
		Run.Tap("Down", 20);
	}
	Run.Tap("Enter", 60);
	// The line stands above Back, and Auto Fire above it.
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	const auto IsSo = [&Host](bool bStays, EAutoFire Rate) { return Host.Chosen.Touch.bFireStays == bStays && Host.Chosen.Rules.AutoFire == Rate; };
	Run.Tap("Enter", 20);
	CHECK(IsSo(true, EAutoFire::SecondGame));
	Run.Tap("Enter", 20);
	CHECK(IsSo(false, EAutoFire::SecondGame));
	// A rate that is chosen already stays.
	Run.Tap("Up", 20);
	Run.Tap("Right", 20);
	Run.Tap("Down", 20);
	Run.Tap("Enter", 20);
	CHECK(IsSo(true, EAutoFire::Fast));
	// Without one the button cannot stay on, and the next turn is on again.
	Run.Tap("Up", 20);
	Run.Tap("Right", 20);
	Run.Tap("Right", 20);
	REQUIRE(IsSo(true, EAutoFire::Off));
	Run.Tap("Down", 20);
	Run.Tap("Enter", 20);
	CHECK(IsSo(true, EAutoFire::SecondGame));
	// The second game's weapons need none.
	Host.Chosen.Touch.bFireStays = false;
	Host.Chosen.Rules.AutoFire = EAutoFire::Off;
	Host.Chosen.Styles.ArmsInFirstGame = EPlayStyle::SecondGame;
	Run.Tap("Enter", 20);
	CHECK(IsSo(true, EAutoFire::Off));
	Run.Tap("Enter", 20);
	CHECK(IsSo(false, EAutoFire::Off));
}

TEST_CASE("The second game's longest page of settings can be read on a phone, and goes along to its last line", "[Jazz2][Shell][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 LeastApart = 18;
	constexpr int32 OptionsLine = 3;
	constexpr int32 EnhancementsLine = 5;
	Tests::FMadeUpHost Host;
	Host.bTouched = true;
	Host.Chosen.Finished = {true, true};
	Host.Chosen.Styles.ArmsInSecondGame = EPlayStyle::FirstGame;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"}, {1544, 720});
	Tests::EnterLevel(Run);
	Run.Tap("Escape", 60);
	for (const int32 Lines : {OptionsLine, EnhancementsLine})
	{
		for (int32 Line = 0; Line < Lines; ++Line)
		{
			Run.Tap("Down", 20);
		}
		Run.Tap("Enter", 100);
	}
	/** How far the lines are apart, by the letter that all values but one of this page begin with. */
	const auto Apart = [&Run]
	{
		const FFrame& Frame = Run.Game->Latest();
		std::map<std::tuple<int32, int32, int32>, std::set<int32>> Rows;
		for (const FFrameItem& Item : Frame.Items)
		{
			Rows[{Item.Source.X, Item.Source.Y, Item.X}].insert(Item.Y / Frame.PartsOfPixel);
		}
		constexpr std::size_t MostOfThem = 8;
		int32 Least = Run.Game->Latest().Height;
		for (const auto& [Letter, Ys] : Rows)
		{
			std::set<int32> Ways;
			for (auto Next = Ys.begin(); Next != Ys.end() && std::next(Next) != Ys.end(); ++Next)
			{
				Ways.insert(*std::next(Next) - *Next);
			}
			Least = Ys.size() >= MostOfThem && Ways.size() == 1 ? std::min(Least, *Ways.begin()) : Least;
		}
		return Least;
	};
	CHECK(Apart() == LeastApart);
	// Touch Fire is the last line above the way back, and Auto Fire stands above it.
	Run.Tap("Up", 20);
	Run.Tap("Up", 20);
	Run.Tap("Enter", 20);
	CHECK(Host.Chosen.Touch.bFireStays);
	CHECK(Host.Chosen.Rules.AutoFire == EAutoFire::SecondGame);
	CHECK(Apart() == LeastApart);
}

TEST_CASE("Who turns auto fire on fires more in either game's levels", "[Jazz1][Jazz2][Shell][Arms][AutoFire]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const bool bInFirst = GENERATE(true, false);
	const auto Pictures = [bInFirst](EAutoFire Rate)
	{
		constexpr int32 AfterGreeting = 500;
		Tests::FMadeUpHost Host;
		Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
		Host.Chosen.Styles.ArmsInSecondGame = EPlayStyle::FirstGame;
		Host.Chosen.Rules.AutoFire = Rate;
		TResult<std::unique_ptr<IGameShell>> Shell = bInFirst ? Jazz1::FShell::Open(Host.Lent[0], Host, Jazz1::FStartAt{0, 0}) : Jazz2::FShell::Open(Host.Lent[1], Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
		REQUIRE(Shell);
		Shell.Value()->SetArea({1280, 800});
		Tests::FShellRun Run(std::move(Shell.Value()), Host);
		Run.Step(AfterGreeting);
		REQUIRE(Run.Game->IsPlaying());
		Run.Press("SpaceBar");
		std::size_t Items = 0;
		for (int32 Step = 0; Step < HeldFor; ++Step)
		{
			Run.Step();
			Items += Run.Game->Latest().Items.size();
		}
		return Items;
	};
	const std::size_t Once = Pictures(EAutoFire::Off);
	CHECK(Pictures(EAutoFire::Rapid) > Once + HeldFor);
}
