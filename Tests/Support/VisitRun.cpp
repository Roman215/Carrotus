#include "Support/VisitRun.h"

#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

namespace Carrotus::Tests
{
	bool HasAllGames()
	{
		return PlayerGames().HasEverything();
	}

	FMadeUpHost HostOf(EEdition Running)
	{
		FMadeUpHost Host;
		Host.Lent = PlayerGames().Editions;
		for (const FInstalledEdition& Installed : Host.Lent)
		{
			if (Installed.Edition != Running)
			{
				Host.Others.push_back(Installed.Edition);
			}
		}
		return Host;
	}

	FShellRun Enter(FMadeUpHost& Host, const FGameEntry& Entry)
	{
		const FInstalledEdition& Installed = *PlayerGames().Find(Entry.Game);
		TResult<std::unique_ptr<IGameShell>> Game = EditionOf(Entry.Game).Game == EGame::Jazz1 ? Jazz1::FShell::Open(Installed, Host, Entry) : Jazz2::FShell::Open(Installed, Host, Entry);
		REQUIRE(Game);
		Game.Value()->SetArea({640, 480});
		return FShellRun(std::move(Game.Value()), Host);
	}

	void Tap(FShellRun& Run, std::string_view Key, int32 Times, int32 StepsAfter)
	{
		for (int32 Done = 0; Done < Times; ++Done)
		{
			Run.Tap(Key, StepsAfter);
		}
	}
}
