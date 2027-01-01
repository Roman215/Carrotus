#pragma once

#include "Jazz2/Play/PlayerState.h"
#include "Settings/PlayerSettings.h"
#include "Shell/ControlInput.h"

#include <array>
#include <vector>

namespace Carrotus::Jazz2
{
	/** What each player holds down, by what they play with. Whoever plays alone has the keyboard and every controller. */
	class FPlayerControls
	{
	public:
		using FInputs = std::array<FPlayerInput, MostPlayers>;

		explicit FPlayerControls(std::vector<EControlSet> InSets) : Sets(std::move(InSets)) {}

		/** A pause ends when somebody fires, and nobody shoots before they have let go. */
		FInputs Read(const FControlInput& Input, const FControlBindings& SecondKeyboard, bool bAlwaysRuns, bool& bIsPaused);

	private:
		std::vector<EControlSet> Sets;
		bool bFireEndedPause = false;
	};
}
