#include "PlayerControls.h"

#include "Shell/PartyInput.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr bool Holds(uint32 Held, EAction Action)
		{
			return (Held & FStepInput::Bit(Action)) != 0;
		}

		/** Of two opposite ways right and down count. */
		FPlayerInput InputOf(uint32 Held)
		{
			FPlayerInput Input;
			Input.X = static_cast<int8>(Holds(Held, EAction::Right) ? 1 : Holds(Held, EAction::Left) ? -1 : 0);
			Input.Y = static_cast<int8>(Holds(Held, EAction::Down) ? 1 : Holds(Held, EAction::Up) ? -1 : 0);
			Input.bFire = Holds(Held, EAction::Fire);
			Input.bNextWeapon = Holds(Held, EAction::NextWeapon);
			Input.bJump = Holds(Held, EAction::Jump);
			Input.bRun = Holds(Held, EAction::Run);
			return Input;
		}
	}

	FPlayerControls::FInputs FPlayerControls::Read(const FControlInput& Input, const FControlBindings& SecondKeyboard, bool bAlwaysRuns, bool& bIsPaused)
	{
		FInputs Inputs{};
		const bool bAlone = Sets.size() < 2;
		for (std::size_t Player = 0; Player < std::min(std::max<std::size_t>(Sets.size(), 1), Inputs.size()); ++Player)
		{
			FPlayerInput& Now = Inputs[Player];
			Now = InputOf(HeldBy(Input, SecondKeyboard, Sets, Player));
			Now.bRun = Now.bRun || (bAlone && bAlwaysRuns);
			bFireEndedPause = Now.bFire && (bFireEndedPause || bIsPaused);
			bIsPaused = bIsPaused && !Now.bFire;
			Now.bFire = Now.bFire && !bFireEndedPause;
		}
		return Inputs;
	}
}
