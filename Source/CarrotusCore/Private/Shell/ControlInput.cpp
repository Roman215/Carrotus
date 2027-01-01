#include "Shell/ControlInput.h"

#include <algorithm>

namespace Carrotus
{
	bool FControlInput::IsPressed(EAction Action, bool bPlaying) const
	{
		return std::ranges::any_of(
			Step.KeysPressed, [&](const std::string& Key) { return Controls->ActionOf(Key, bPlaying) == Action; });
	}

	bool FControlInput::IsFreePressed(std::string_view Key) const
	{
		return IsFree(Key) && std::ranges::find(Step.KeysPressed, Key) != Step.KeysPressed.end();
	}

	bool FControlInput::IsFreeHeld(std::string_view Key) const
	{
		return IsFree(Key) && std::ranges::find(Step.KeysHeld, Key) != Step.KeysHeld.end();
	}
}
