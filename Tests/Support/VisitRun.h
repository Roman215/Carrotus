#pragma once

#include "Shell/GameEntry.h"
#include "Support/ShellRun.h"

namespace Carrotus::Tests
{
	bool HasAllGames();
	/** Somebody who has all games, of which one runs. */
	FMadeUpHost HostOf(EEdition Running);
	/** A game as it is entered from another one. */
	FShellRun Enter(FMadeUpHost& Host, const FGameEntry& Entry);
	void Tap(FShellRun& Run, std::string_view Key, int32 Times, int32 StepsAfter = 10);
}
