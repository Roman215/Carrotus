#pragma once

#include "Jazz1/Formats/SavedGame.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/Jazz2Shell.h"
#include "Support/OwnEpisodes.h"
#include "Support/VisitRun.h"

#include <catch_amalgamated.hpp>

#include <string>
#include <string_view>

// How somebody plays an episode of their own from one level to the next, and saves it.
namespace Carrotus::Tests
{
	/** Longer than the way to another planet takes. */
	inline constexpr int32 LongWait = 1500;
	inline constexpr int32 WindowOpens = 40;
	/** The first game's sign that ends a level, and the one that leads to a secret one. */
	inline constexpr uint8 EndSign = 0x1b;
	inline constexpr uint8 ExitSign = 0x29;
	/** The second's cells that end a level, and those that do so for a secret one. */
	inline constexpr std::string_view LevelEnds = "17";
	inline constexpr std::string_view LevelEndsInSecret = "17:1";

	inline void WaitForLevel(FShellRun& Run)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }, LongWait));
	}

	/** The first game's signs have to be shot. */
	inline void LeaveLevel(FShellRun& Run)
	{
		for (int32 Try = 0; Try < 100 && Run.Game->IsPlaying(); ++Try)
		{
			Run.Tap("SpaceBar", 20);
		}
		REQUIRE_FALSE(Run.Game->IsPlaying());
	}

	inline void WaitForNext(FShellRun& Run)
	{
		LeaveLevel(Run);
		// The first game counts up what was done, and goes on after a key.
		for (int32 Try = 0; Try < 40 && !Run.Game->IsPlaying(); ++Try)
		{
			Run.Tap("Enter", 50);
		}
		WaitForLevel(Run);
	}

	inline bool ComesHome(FShellRun& Run, const FMadeUpHost& Host)
	{
		LeaveLevel(Run);
		for (int32 Try = 0; Try < 60 && !Host.WentTo; ++Try)
		{
			Run.Tap("Enter", 50);
		}
		return Host.WentTo && Host.WentTo->bToMenus;
	}

	inline Jazz1::FSavedGame SaveFirst(FShellRun& Run, FMadeUpHost& Host)
	{
		Host.Files.erase("SAVE.0");
		// No window opens as long as the level comes out of the dark.
		Run.Step(100);
		Run.Tap("F6", WindowOpens);
		Run.Tap("Enter");
		Run.Tap("Enter", 50);
		REQUIRE(Host.Files.contains("SAVE.0"));
		const TResult<Jazz1::FSavedGame> Saved = Jazz1::ReadSavedGame(Host.Files.at("SAVE.0"));
		REQUIRE(Saved);
		return Saved.Value();
	}

	inline Jazz2::FSavedLevel SaveSecond(FShellRun& Run, FMadeUpHost& Host)
	{
		Host.Files.erase("SAVEGAME.000");
		Run.Tap("F6", 20);
		Run.Tap("Enter");
		Run.Tap("Enter", 5);
		REQUIRE(Host.Files.contains("SAVEGAME.000"));
		const TResult<Jazz2::FSavedLevel> Saved = Jazz2::ReadSavedLevel(Host.Files.at("SAVEGAME.000"));
		REQUIRE(Saved);
		return Saved.Value();
	}

	inline constexpr std::string_view Three = "name = \"Three\"\nworld 1 = \"Here\"\nworld 1 levels = \"one, two, hidden\"\nworld 2 = \"There\"\nworld 2 levels = \"last\"\n";

	/** Who begins in one of its levels is at its end at once, by the way that Leaves names, but for the second, in which nothing happens. */
	inline void WriteThree(const FScratchFolder& Files, bool bBySecret)
	{
		// Not every level's things have a way to a secret level among them.
		const std::string_view Model = bBySecret ? "jazz1/level1.000" : "jazz1/level0.000";
		const std::string End = std::to_string(EventOfKind(Model, EndSign));
		constexpr std::string_view Other = "jazz1/level0.012";
		const std::string OtherEnd = std::to_string(EventOfKind(Other, EndSign));
		WriteEpisode(Files, "Three", Three);
		const std::string Secret = std::to_string(EventOfKind("jazz1/level1.000", ExitSign));
		WriteLevel(Files, "Three", "one", LevelAround(Model, bBySecret ? Secret : End, "secret = \"hidden\"\n"));
		WriteLevel(Files, "Three", "two", "from = \"jazz1/level0.000\"\nbegins = \"as it is\"\n");
		WriteLevel(Files, "Three", "hidden", "from = \"jazz1/level1.000\"\nbegins = \"as it is\"\nis secret = \"yes\"\nname = \"Nobody knows\"\n");
		WriteLevel(Files, "Three", "last", LevelAround(Other, OtherEnd));
	}

	inline FVisit VisitTo(std::string Name) { return {EEdition::Jazz1, std::move(Name), 1, {EVisitor::FirstJazz}}; }
}
