#include "Jazz1/Shell/Shell.h"
#include "Support/FirstShell.h"
#include "Support/Jazz2Shell.h"
#include "Support/PlayedKeys.h"
#include "Support/PlayerGames.h"
#include "Support/StepsBetween.h"

#include <algorithm>
#include <array>
#include <catch_amalgamated.hpp>
#include <cstdio>
#include <format>
#include <initializer_list>

using namespace Carrotus;

namespace
{
	namespace PlayKey = Jazz1::PlayKey;

	constexpr std::array<std::pair<uint16, std::string_view>, 7> Names{{{PlayKey::Left, "Left"}, {PlayKey::Right, "Right"}, {PlayKey::Up, "Up"}, {PlayKey::Down, "Down"}, {PlayKey::Jump, "LeftAlt"}, {PlayKey::Fire, "SpaceBar"},
		{PlayKey::NextWeapon, "LeftControl"}}};

	/** Looks at three steps out of so many, in a row, since a thing's way is compared with the one before. */
	Tests::FStepsBetween PlayAndLook(Tests::FShellRun& Run, uint32 Seed, int32 Steps, int32 Every)
	{
		Tests::FStepsBetween Between;
		uint16 Held = 0;
		int32 Step = 0;
		for (const uint16 Keys : Tests::PlayedKeys(Seed, static_cast<std::size_t>(Steps)))
		{
			for (const auto& [Bit, Key] : Names)
			{
				if ((Keys & Bit) != (Held & Bit))
				{
					(Keys & Bit) != 0 ? Run.Press(Key) : Run.Release(Key);
				}
			}
			Held = Keys;
			Run.Step();
			if (++Step % Every < 3)
			{
				Between.Look(*Run.Game, Step);
			}
		}
		return Between;
	}

	void Tell(const Tests::FStepsBetween& Between, std::string_view Name)
	{
		constexpr std::array<std::string_view, 4> Faults{"flashes", "unkeyed", "same key", "slides"};
		for (const auto& [Which, Found] : Between.All())
		{
			const auto& [Fault, Layer, What] = Which;
			std::puts(std::format("{}: {} {} most {} layer {} {}: {}", Name, Faults[static_cast<std::size_t>(Fault)], Found.Count, Found.Most, Layer, What, Found.Example).c_str());
		}
		std::fflush(stdout);
	}

	/** The numbers of a panel are written anew where they belong, and are not on their way. */
	void CheckAll(const Tests::FStepsBetween& Between, std::initializer_list<int32> LayersOfNumbers)
	{
		using EFault = Tests::FStepsBetween::EFault;
		// Letters that fly in and pictures that change let a little show through; a wall drawn too late shows far more.
		constexpr int32 MostOfFlash = 40;
		for (const auto& [Which, Found] : Between.All())
		{
			const auto& [Fault, Layer, What] = Which;
			INFO(What << " in layer " << Layer << ", " << Found.Example);
			CHECK((Fault != EFault::Flashes || Found.Most < MostOfFlash));
			CHECK(Fault != EFault::SameKey);
			CHECK((Fault != EFault::Unkeyed || std::ranges::find(LayersOfNumbers, Layer) != LayersOfNumbers.end()));
		}
	}

	/** Which of many ways to set the games up. */
	void SetUp(Tests::FMadeUpHost& Host, int32 Way)
	{
		Host.Lent = Tests::PlayerGames().Editions;
		FPlayerSettings& Chosen = Host.Chosen;
		Chosen.Finished = {true, true};
		Chosen.Display.FirstHud = Chosen.Display.SecondHud = Way % 2 == 0 ? EHud::FirstGame : EHud::SecondGame;
		Chosen.Display.FirstCamera = Chosen.Display.SecondCamera = Way / 2 % 2 == 0 ? ELike::FirstGame : ELike::SecondGame;
		Chosen.Rules.bShowsEnemies = Chosen.Rules.bShowsItems = Chosen.Rules.bShowsWaysOut = Way % 3 != 0;
		Chosen.Rules.bSeeThroughPassages = Way % 5 < 3;
		Chosen.Styles.InFirstGame = Chosen.Styles.InSecondGame = Way / 4 % 2 == 0 ? EPlayStyle::FirstGame : EPlayStyle::SecondGame;
		Chosen.Styles.ArmsInFirstGame = Chosen.Styles.ArmsInSecondGame = Way / 4 % 2 == 0 ? EPlayStyle::SecondGame : EPlayStyle::FirstGame;
	}

	void LookAtFirst(EEdition Edition, FDisplaySize Area, bool bMixes)
	{
		const FGameFolder Folder(Tests::PlayerGames().Find(Edition)->Folder());
		int32 Way = 0;
		for (int32 World = 0; World < 100; ++World)
		{
			for (int32 Level = 0; Level < 4; ++Level)
			{
				if (Folder.Has(std::format("LEVEL{}.{:03}", Level, World)))
				{
					++Way;
					Tests::FMadeUpHost Host;
					Jazz1::FStartAt Start{World, Level};
					if (bMixes)
					{
						SetUp(Host, Way);
						Start.Party.Heroes[0] = static_cast<Jazz1::EHero>(Way % 4);
						Start.Party.Count = 1 + Way % 3 / 2;
					}
					Tests::FShellRun Run = Tests::FirstShell::Open(Edition, Host, Start);
					Run.Game->SetArea(Area);
					REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
					Tell(PlayAndLook(Run, Catch::rngSeed(), 600, 6), std::format("{}-{} way {}", World, Level, bMixes ? Way : 0));
				}
			}
		}
	}

	void LookAtSecond(EEdition Edition, FDisplaySize Area, bool bMixes)
	{
		int32 Way = 0;
		for (const std::string& Name : FGameFolder(Tests::PlayerGames().Find(Edition)->Folder()).Names(".j2l"))
		{
			++Way;
			Tests::FMadeUpHost Host;
			Jazz2::FStartAt Start;
			Start.Level = Name;
			if (bMixes)
			{
				SetUp(Host, Way);
				Start.Character = std::array{Jazz2::Character::Jazz, Jazz2::Character::Spaz, Jazz2::Character::Lori, Jazz2::Character::FirstJazz}[static_cast<std::size_t>(Way % 4)];
			}
			Tests::FShellRun Run = Tests::OpenJazz2(Host, Start, Area, Edition);
			if (Tests::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }))
			{
				Tell(PlayAndLook(Run, Catch::rngSeed(), 400, 8), std::format("{} way {}", Name, bMixes ? Way : 0));
			}
		}
	}
}

TEST_CASE("What shows between two steps of the first game shows at one of them", "[Jazz1][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const auto [World, Level] = GENERATE(std::pair{0, 0}, std::pair{1, 0}, std::pair{2, 0});
	CAPTURE(World, Level);
	Tests::FMadeUpHost Host;
	Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, Jazz1::FStartAt{World, Level});
	Run.Game->SetArea({640, 480});
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	CheckAll(PlayAndLook(Run, 11, 400, 8), {});
}

TEST_CASE("What shows between two steps shows at one of them for a guest too, with all that is shown for who wants it", "[Jazz1][Jazz2][Guests][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = Tests::PlayerGames().Editions;
	Host.Chosen.Rules.bShowsEnemies = Host.Chosen.Rules.bShowsItems = Host.Chosen.Rules.bShowsWaysOut = true;
	Host.Chosen.Rules.bSeeThroughPassages = true;
	Jazz1::FStartAt Start{0, 0};
	Start.Party.Heroes[0] = GENERATE(Jazz1::EHero::Jazz, Jazz1::EHero::Lori);
	CAPTURE(static_cast<int32>(Start.Party.Heroes[0]));
	Tests::FShellRun Run = Tests::FirstShell::Open(EEdition::Jazz1, Host, Start);
	Run.Game->SetArea({640, 480});
	REQUIRE(Tests::FirstShell::WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
	CheckAll(PlayAndLook(Run, 11, 400, 8), {});
}

TEST_CASE("What shows between two steps of the second game shows at one of them", "[Jazz2][Shell]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const bool bLikeFirst = GENERATE(false, true);
	CAPTURE(bLikeFirst);
	Tests::FMadeUpHost Host;
	Host.Lent = Tests::PlayerGames().Editions;
	Host.Chosen.Display.SecondHud = bLikeFirst ? EHud::FirstGame : EHud::SecondGame;
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1.j2l"});
	Tests::EnterLevel(Run);
	CheckAll(PlayAndLook(Run, 11, 160, 4), {10});
}

// Every level of every edition, for the eye: "[StepsBetween]", or its parts at once.
TEST_CASE("Look between steps, part 1", "[.][StepsBetween][Between1]")
{
	LookAtFirst(EEdition::Jazz1, {640, 480}, false);
}

TEST_CASE("Look between steps, part 2", "[.][StepsBetween][Between2]")
{
	LookAtSecond(EEdition::Jazz2, {640, 480}, false);
}

TEST_CASE("Look between steps, part 3", "[.][StepsBetween][Between3]")
{
	LookAtFirst(EEdition::HolidayHare95, {640, 480}, false);
	LookAtSecond(EEdition::ChristmasChronicles, {640, 480}, false);
}

TEST_CASE("Look between steps, part 4", "[.][StepsBetween][Between4]")
{
	LookAtFirst(EEdition::Jazz1, {900, 480}, true);
}

TEST_CASE("Look between steps, part 5", "[.][StepsBetween][Between5]")
{
	LookAtSecond(EEdition::Jazz2, {900, 480}, true);
}
