#pragma once

#include "Jazz2/Shell/Shell.h"
#include "Support/ShellRun.h"

#include <filesystem>
#include <initializer_list>

namespace Carrotus::Tests
{
	/** The player's second game, which has to be there, with somebody at its keys. */
	FShellRun OpenJazz2(FMadeUpHost& Host, std::optional<Jazz2::FStartAt> StartAt = {}, FDisplaySize Size = {640, 480}, EEdition Edition = EEdition::Jazz2);

	/** A folder with what the second game cannot start without, and these files of the player's copy. */
	FInstalledEdition CopyOf(const FInstalledEdition& Whole, const std::filesystem::path& Folder, std::initializer_list<std::string_view> Files);
	FShellRun OpenCopy(const FInstalledEdition& Copy, FMadeUpHost& Host, std::optional<Jazz2::FStartAt> StartAt = {}, FDisplaySize Size = {640, 480});

	/** Steps until something is so; false when it is not after so many. */
	bool WaitFor(FShellRun& Run, const std::function<bool()>& Condition, int32 MostSteps = 1000);
	bool ShowsLevel(const FShellRun& Run);
	void EnterLevel(FShellRun& Run);
	/** From the title to the main page. */
	void GoToMainPage(FShellRun& Run);

	/** What the latest step shows, as a graphics card draws it. */
	FColourRaster Seen(const FShellRun& Run);
	/** So much of a part of it is not black; of all of it when the part is empty. */
	double Brightness(const FShellRun& Run, FBox Part = {});
}
