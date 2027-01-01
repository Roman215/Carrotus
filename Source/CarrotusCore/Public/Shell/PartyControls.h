#pragma once

#include "Settings/PlayerSettings.h"
#include "Shell/ShellHost.h"

#include <optional>
#include <span>
#include <vector>

namespace Carrotus
{
	/** What there is to play with: two share the keyboard, and each controller is good for one more. */
	CARROTUSCORE_API std::vector<EControlSet> ControlsThere(const IShellHost& Host);

	/**
	 * What each of so many players at one machine plays with. What they have chosen counts as long as it is there and nobody before them has
	 * it. The others get a controller each, or where there are not enough, the first of them the keyboard. Where there are more players than
	 * things to play with, the last ones wait for a controller.
	 */
	CARROTUSCORE_API std::vector<EControlSet> ControlsOf(const FSecondGameOptions& Options, const IShellHost& Host, int32 Count);
	/** Enters them in the options. */
	void SettleControls(FSecondGameOptions& Options, const IShellHost& Host, int32 Count);
	/** One of them has chosen; whoever comes after them and has the same gets something else. */
	void ChooseControls(FSecondGameOptions& Options, const IShellHost& Host, int32 Count, int32 Player, EControlSet Set);

	/** The controller that was just pressed for a player's controls, unless they or somebody before them have it already. */
	std::optional<EControlSet> PressedFor(std::span<const EControlSet> Now, int32 Player, std::optional<int32> Controller);
}
