#include "Jazz2/Shell/SavedLevel.h"
#include "Support/FirstJazzVisit.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

using Tests::FSecondVisit;
using Tests::InviteFirstJazz;
using Tests::LevelWith;

namespace
{
	constexpr int32 Unit = 0x10000;

	struct FGuestLevel : FSecondVisit
	{
		using FSecondVisit::FSecondVisit;

		/** How many pixels up it goes with these keys. */
		int32 Rise(const FPlayerInput& Input)
		{
			constexpr int32 Longest = 150;
			const int32 Ground = Player().Y;
			int32 Top = Ground;
			for (int32 Count = 0; Count < Longest; ++Count)
			{
				Step(Input);
				Top = std::min(Top, Player().Y);
			}
			return (Ground - Top) / Unit;
		}
	};
}

TEST_CASE("The first game's Jazz jumps in the second as at home, and as high as its own", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = InviteFirstJazz(Game);
	const FPlayWorld World = LevelWith(Game, "castle1", Jazz);
	const FPlayWorld AtHome = LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame);
	const auto JumpAfter = [&](int32 Character, int32 RunUp, bool bRuns)
	{
		FGuestLevel Visit(Character == Character::FirstJazz ? World : AtHome, Character);
		Visit.Step({}, 150);
		Visit.Step({.X = 1, .bRun = bRuns}, RunUp);
		return Visit.Rise({.X = static_cast<int8>(RunUp > 0 ? 1 : 0), .bJump = true, .bRun = bRuns});
	};
	const int32 Standing = JumpAfter(Character::FirstJazz, 0, false);
	CHECK(Standing == 136);
	CHECK(std::abs(Standing - JumpAfter(Character::Jazz, 0, false)) <= 8);
	for (const bool bRuns : {false, true})
	{
		CAPTURE(bRuns);
		CHECK(JumpAfter(Character::FirstJazz, 60, bRuns) >= JumpAfter(Character::Jazz, 60, bRuns));
	}

	SECTION("He gathers speed as at home: a pixel at once, another every eighth step, six at most")
	{
		FGuestLevel Visit(World, Character::FirstJazz);
		Visit.Step({}, 150);
		std::vector<int32> Speeds;
		for (int32 Count = 0; Count < 60; ++Count)
		{
			Visit.Step({.X = 1});
			Speeds.push_back((Visit.Player().SpeedX + Unit / 2) / Unit);
		}
		CHECK(Speeds.front() == 1);
		CHECK(std::ranges::is_sorted(Speeds));
		CHECK(Speeds.back() == 6);
		CHECK(std::ranges::count(Speeds, 3) == 8);
	}
	SECTION("Letting go of the key ends a jump early")
	{
		FGuestLevel Visit(World, Character::FirstJazz);
		Visit.Step({}, 150);
		const int32 Ground = Visit.Player().Y;
		Visit.Step({.bJump = true}, 6);
		const int32 After = (Ground - Visit.Player().Y) / Unit;
		CHECK(After + Visit.Rise({}) < Standing - 40);
	}
	SECTION("He falls no faster than at home, but for a stomp")
	{
		FGuestLevel Visit(World, Character::FirstJazz);
		Visit.Step({}, 150);
		int32 Fastest = 0;
		FPlayerInput Keys{.bJump = true};
		int32 Before = Visit.Player().Y;
		for (int32 Count = 0; Count < 90; ++Count)
		{
			Visit.Step(Keys);
			Fastest = std::max(Fastest, Visit.Player().Y - Before);
			Before = Visit.Player().Y;
		}
		CHECK(Fastest == 6 * Unit);
		Visit.Step({.bJump = true}, 30);
		Before = Visit.Player().Y;
		for (int32 Count = 0; Count < 60; ++Count)
		{
			Visit.Step({.Y = 1});
			Fastest = std::max(Fastest, Visit.Player().Y - Before);
			Before = Visit.Player().Y;
		}
		CHECK(Fastest == 10 * Unit);
	}
}

TEST_CASE("The first game's Jazz swims and leaps out of the second's water", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = InviteFirstJazz(Game);
	const FPlayWorld World = LevelWith(Game, "carrot1", Jazz);
	const FPlayWorld AtHome = LevelWith(Game, "carrot1", Jazz, EPlayStyle::SecondGame);
	const auto LeapOf = [&](int32 Character)
	{
		FGuestLevel Visit(Character == Character::FirstJazz ? World : AtHome, Character);
		Visit.Step({}, 150);
		const int32 Surface = Visit.Player().Y - 40 * Unit;
		Visit.State->WaterLevel = Visit.State->WaterTarget = Surface;
		Visit.Step({}, 5);
		CHECK(Visit.Player().bUnderWater);
		int32 Highest = Visit.Player().Y;
		int32 Splashes = 0;
		bool bWasUnder = true;
		for (int32 Count = 0; Count < 120; ++Count)
		{
			Visit.Step({.Y = -1, .bJump = true});
			Highest = std::min(Highest, Visit.Player().Y);
			Splashes += !bWasUnder && Visit.Player().bUnderWater ? 1 : 0;
			bWasUnder = Visit.Player().bUnderWater;
		}
		CHECK(Splashes <= 1);
		return (Surface - Highest) / Unit;
	};
	const int32 Leap = LeapOf(Character::FirstJazz);
	CAPTURE(Leap);
	CHECK(std::abs(Leap - LeapOf(Character::Jazz)) <= 4);
}

TEST_CASE("The first game's Jazz plays the second's levels, seen and heard all the while", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr std::size_t Steps = 4000;
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = InviteFirstJazz(Game);
	uint32 Seed = 1;
	for (const std::string_view Level : {"castle1", "castle1n", "carrot1", "carrot1n", "labrat1", "labrat2", "labrat3", "colon1", "colon2", "psych1", "psych2", "psych3", "beach", "beach2",
			 "diam1", "diam3", "tube1", "tube2", "tube3", "medivo1", "medivo2", "jung1", "jung2", "hell", "hell2", "damn", "damn2"})
	{
		CAPTURE(Level);
		const FPlayWorld World = LevelWith(Game, Level, Jazz);
		FGuestLevel Visit(World, Character::FirstJazz);
		int32 Unseen = 0;
		int32 Furthest = 0;
		const int32 Start = Visit.Player().X;
		const int32 StartY = Visit.Player().Y;
		int32 Heard = 0;
		for (const FPlayerInput& Input : Tests::HeldKeys(++Seed, Steps))
		{
			Visit.Step(Input);
			const FPlayer& P = Visit.Player();
			Furthest = std::max({Furthest, std::abs(P.X - Start) / Unit, std::abs(P.Y - StartY) / Unit});
			const bool bShows = P.Character != Character::FirstJazz || World.Bank.IsOf(P.Frame, Character::FirstJazz);
			Unseen += bShows && World.Bank.Frame(P.Frame).Width > 0 ? 0 : 1;
			Heard += static_cast<int32>(std::ranges::count_if(Visit.State->Sounds, [&](const FSoundPlace& Place) { return Place.Sample >= static_cast<int32>(Jazz->Set.FirstSample); }));
		}
		CHECK(Unseen <= 1);
		CHECK(Furthest > 140);
		CHECK(Heard > 0);
	}
}

TEST_CASE("In the second game everybody moves by the style alone, whoever they are", "[Jazz1][Jazz2][FirstJazz][Style]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = InviteFirstJazz(Game);
	constexpr int32 Start = 128 * Unit;
	for (const EPlayStyle Style : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		const FPlayWorld World = LevelWith(Game, "castle1", Jazz, Style);
		const auto PathOf = [&World](int32 Character)
		{
			FGuestLevel Visit(World, Character);
			Visit.Step({}, 150);
			// The level lets some of them begin elsewhere.
			Visit.Player().X = Start;
			std::vector<std::array<int32, 2>> Path;
			// A walk there and back, a run, and jumps, none of them long enough for a special move.
			for (int32 Count = 0; Count < 240; ++Count)
			{
				const int32 Part = Count % 120;
				Visit.Step({.X = static_cast<int8>(Count < 120 ? 1 : -1), .bJump = Part >= 40 && Part < 60, .bRun = Count >= 40 && Count < 80});
				Path.push_back({Visit.Player().X, Visit.Player().Y});
			}
			return Path;
		};
		const std::vector<std::array<int32, 2>> His = PathOf(Character::FirstJazz);
		for (const int32 Other : {Character::Jazz, Character::Spaz, Character::Lori})
		{
			CAPTURE(static_cast<int32>(Style), Other);
			const std::vector<std::array<int32, 2>> Theirs = PathOf(Other);
			const auto [Here, There] = std::ranges::mismatch(His, Theirs);
			CAPTURE(Here - His.begin(), Here != His.end() ? *Here : His.back(), There != Theirs.end() ? *There : Theirs.back());
			CHECK(Here == His.end());
		}
		FGuestLevel Visit(World, Character::FirstJazz);
		Visit.Step({}, 150);
		Visit.Step({.X = 1}, 40);
		CHECK((Visit.Player().SpeedX > 4 * Unit) == (Style == EPlayStyle::FirstGame));
	}
}

TEST_CASE("Without the first game its Jazz gives way to the second's", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const FPlayWorld World = LevelWith(Game, "castle1", nullptr);
	FGuestLevel Visit(World, Character::FirstJazz);
	CHECK(Visit.Player().Character == Character::Jazz);
	CHECK(Visit.Player().OwnCharacter == Character::Jazz);
	Visit.Step({.X = 1}, 60);
	CHECK(World.Bank.IsOf(Visit.Player().Frame, Character::Jazz));
}

TEST_CASE("The first game's Jazz is chosen in the menus and saved with a game", "[Jazz1][Jazz2][FirstJazz]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1)};
	const auto IsHe = [](const FSavedLevel& Saved) { return Saved.Play && Saved.Play->Players[0].Character == Character::FirstJazz; };
	const auto SaveNow = [&Host](Tests::FShellRun& Run)
	{
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Type("Hare");
		Run.Step(3);
		Run.Tap("Enter", 5);
		REQUIRE(Host.Files.contains("SAVEGAME.000"));
		TResult<FSavedLevel> Saved = ReadSavedLevel(Host.Files.find("SAVEGAME.000")->second);
		REQUIRE(Saved);
		return std::move(Saved.Value());
	};
	const auto GoToMenus = [](Tests::FShellRun& Run)
	{
		Run.Step(200);
		Run.Tap("Escape", 8);
		Run.Tap("Escape", 100);
		Run.Tap("Enter", 100);
	};
	{
		Tests::FShellRun Run = Tests::OpenJazz2(Host);
		GoToMenus(Run);
		// New game, one player, the first episode.
		for (int32 Page = 0; Page < 3; ++Page)
		{
			Run.Tap("Enter", 60);
		}
		Run.Tap("Left", 60);
		CHECK(Tests::Brightness(Run) > 0.3);
		Run.Tap("Enter", 60);
		Run.Tap("Down", 60);
		Run.Tap("Enter", 60);
		Tests::EnterLevel(Run);
		Run.Step(100);
		CHECK(IsHe(SaveNow(Run)));
		Run.Step(60);
	}
	// Without the first game the saved one goes on with the Jazz there is.
	for (const bool bLent : {true, false})
	{
		CAPTURE(bLent);
		Host.Lent.resize(bLent ? 1 : 0);
		Tests::FShellRun Run = Tests::OpenJazz2(Host);
		GoToMenus(Run);
		Run.Tap("Down", 20);
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 60);
		Tests::EnterLevel(Run);
		Run.Step(60);
		CHECK(IsHe(SaveNow(Run)) == bLent);
	}
}
