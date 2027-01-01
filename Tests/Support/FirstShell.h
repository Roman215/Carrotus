#pragma once

#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Play/Cheats.h"
#include "Jazz1/Shell/Shell.h"
#include "Support/Jazz1Game.h"
#include "Support/ShellRun.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <optional>
#include <span>

/** The first game's screens, gone through by somebody at its keys. */
namespace Carrotus::Tests::FirstShell
{
	/** Longer than the way to another planet takes, the longest there is to wait for. */
	inline constexpr int32 LongWait = 1500;

	inline Tests::FShellRun Open(EEdition Edition, Tests::FMadeUpHost& Host, std::optional<Jazz1::FStartAt> StartAt = {})
	{
		TResult<std::unique_ptr<IGameShell>> Game = Jazz1::FShell::Open(*Tests::PlayerGames().Find(Edition), Host, StartAt);
		REQUIRE(Game);
		return Tests::FShellRun(std::move(Game.Value()), Host);
	}

	/** Steps until something is so. */
	inline bool WaitFor(Tests::FShellRun& Run, const auto& Condition, int32 MostSteps = LongWait)
	{
		for (int32 Step = 0; Step < MostSteps && !Condition(); ++Step)
		{
			Run.Step();
		}
		return Condition();
	}

	/** A window opens over some steps, and listens only then. */
	inline constexpr int32 WindowOpens = 40;

	/** A bonus stage whose ground is looked up for each pixel of the display. */
	inline bool ShowsFineStage(const Tests::FShellRun& Run)
	{
		const std::vector<FFrameView>& Views = Run.Game->Latest().Views;
		return !Views.empty() && Views.front().Floor.Map != FFrameFloor::None;
	}

	/** Levels have sheets with odd numbers. */
	inline bool ShowsLevel(const Tests::FShellRun& Run)
	{
		return Run.Game->SheetNumber() % 2 == 1 && !ShowsFineStage(Run);
	}

	/** Whether a bonus stage has the colours of another than Jazz. */
	inline bool IsGuestInStage(Tests::FShellRun& Run)
	{
		Run.Game->Prepare(1.0);
		const std::span<const FColour> OfGuest = std::span(Run.Game->Latest().Colours[0]).subspan(Jazz1::FBonusWorld::GuestColours, 16);
		return std::ranges::any_of(OfGuest, [&](const FColour& Colour) { return Colour != OfGuest[0]; });
	}

	inline void GoToMenu(Tests::FShellRun& Run)
	{
		Run.Step(100);
		Run.Tap("Escape", 100);
	}

	/** From the main menu to where Jazz can play the first level of a new game. */
	inline void BeginNewGame(Tests::FShellRun& Run)
	{
		Run.Tap("Enter", 60);
		Run.Tap("Enter", 100);
		Run.Tap("Enter", 100);
		Run.Tap("Enter");
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(100);
	}

	/** Pauses the level and types a word the way a player does. */
	inline void TypeCheat(Tests::FShellRun& Run, const FGameFolder& Folder, Jazz1::ECheat Cheat)
	{
		const TResult<Jazz1::FProgramTables> Tables = Jazz1::ReadProgramTables(Folder.Read("FILE0001.EXE").Value());
		REQUIRE(Tables);
		Run.Tap("P");
		Run.Tap("BackSpace");
		for (const char Letter : Tables.Value().Cheats[static_cast<std::size_t>(Cheat)])
		{
			Run.Tap(std::string_view(&Letter, 1));
		}
	}

	/** In this level the cheat that goes anywhere goes to the end sign, once its dice have found it. */
	inline const Jazz1::FStartAt EarnsStage{4, 1, Jazz1::EDifficulty::Medium};

	inline bool IsInBonusStage(const Tests::FShellRun& Run)
	{
		return Run.Game->IsPlaying() && !ShowsLevel(Run);
	}

	/** Plays that level to its end, and on into its bonus stage. */
	inline void EarnBonusStage(Tests::FShellRun& Run, const FGameFolder& Folder)
	{
		REQUIRE(WaitFor(Run, [&] { return Run.Game->IsPlaying(); }));
		Run.Step(150);
		bool bCame = false;
		for (int32 Try = 0; Try < 100 && !bCame; ++Try)
		{
			TypeCheat(Run, Folder, Jazz1::ECheat::BonusStage);
			Run.Step(20);
			TypeCheat(Run, Folder, Jazz1::ECheat::Warp);
			Run.Step(40);
			// The sign has to be shot, and stands before a wall: a little to the right, and back.
			Run.Play("0:+Right 12:-Right 12:+Left 17:-Left 18:SpaceBar", 40);
			bCame = WaitFor(Run, [&] { return IsInBonusStage(Run); }, 60);
		}
		REQUIRE(bCame);
	}
}
