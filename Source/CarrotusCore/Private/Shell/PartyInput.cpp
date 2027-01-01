#include "Shell/PartyInput.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		uint32 HeldInAll(const FControlInput& Input)
		{
			uint32 Held = 0;
			for (int32 Action = 0; Action < ActionCount; ++Action)
			{
				Held |= Input.IsHeld(static_cast<EAction>(Action)) ? FStepInput::Bit(static_cast<EAction>(Action)) : 0;
			}
			return Held;
		}

		/** What each of the two at one keyboard holds; a key of the second player's is not the first one's besides. */
		uint32 HeldOnKeyboard(const FControlInput& Input, const FControlBindings& SecondKeyboard, bool bSecond, bool bShared)
		{
			uint32 Held = 0;
			for (const std::string& Key : Input.KeysHeld())
			{
				const std::optional<EAction> OfSecond = SecondKeyboard.ActionOf(Key, true);
				const std::optional<EAction> Action = bSecond ? OfSecond : bShared && OfSecond ? std::nullopt : Input.ActionOf(Key, true);
				Held |= Action && FamilyOfKey(Key) == EInputFamily::KeyboardAndMouse ? FStepInput::Bit(*Action) : 0;
			}
			return Held;
		}
	}

	bool HasLostControls(const FControlInput& Input, std::span<const EControlSet> Sets)
	{
		const FLostControllers& Lost = Input.Lost();
		if (Sets.size() < 2)
		{
			return Lost.InUse != 0;
		}
		for (int32 Controller = 0; Controller < ControllerCount; ++Controller)
		{
			if ((Lost.All >> Controller & 1) != 0 && std::ranges::find(Sets, ControllerSet(Controller)) != Sets.end())
			{
				return true;
			}
		}
		return false;
	}

	std::optional<int32> ControllerOf(const FControlInput& Input, std::span<const EControlSet> Sets, std::size_t Player)
	{
		if (Sets.size() < 2)
		{
			return Input.LatestController();
		}
		return Sets[Player] >= EControlSet::FirstController ? std::optional(static_cast<int32>(Sets[Player]) - static_cast<int32>(EControlSet::FirstController)) : std::nullopt;
	}

	bool ShareKeyboard(std::span<const EControlSet> Sets)
	{
		return Sets.size() > 1 && std::ranges::find(Sets, EControlSet::SecondKeyboard) != Sets.end();
	}

	uint32 HeldBy(const FControlInput& Input, const FControlBindings& SecondKeyboard, std::span<const EControlSet> Sets, std::size_t Player)
	{
		if (Sets.size() < 2)
		{
			return HeldInAll(Input);
		}
		const std::optional<int32> Controller = ControllerOf(Input, Sets, Player);
		return Controller ? Input.HeldOn(*Controller) : HeldOnKeyboard(Input, SecondKeyboard, Sets[Player] == EControlSet::SecondKeyboard, ShareKeyboard(Sets));
	}
}
