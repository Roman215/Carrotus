#include "Shell/PartyControls.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		bool Has(std::span<const EControlSet> Sets, EControlSet Set)
		{
			return std::ranges::find(Sets, Set) != Sets.end();
		}
	}

	std::vector<EControlSet> ControlsThere(const IShellHost& Host)
	{
		std::vector<EControlSet> Sets{EControlSet::Keyboard, EControlSet::SecondKeyboard};
		for (int32 Controller = 0; Controller < ControllerCount; ++Controller)
		{
			if (Host.HasController(Controller))
			{
				Sets.push_back(ControllerSet(Controller));
			}
		}
		return Sets;
	}

	std::vector<EControlSet> ControlsOf(const FSecondGameOptions& Options, const IShellHost& Host, int32 Count)
	{
		const std::vector<EControlSet> There = ControlsThere(Host);
		std::vector<std::optional<EControlSet>> Own(static_cast<std::size_t>(Count));
		std::vector<EControlSet> Free;
		for (int32 Set = 0; Set < ControlSetCount; ++Set)
		{
			Free.push_back(static_cast<EControlSet>(Set));
		}
		for (std::size_t Player = 0; Player < Own.size() && Options.bControlsChosen; ++Player)
		{
			const EControlSet Chosen = Options.Players[Player].Controls;
			if (Has(There, Chosen) && std::erase(Free, Chosen) != 0)
			{
				Own[Player] = Chosen;
			}
		}
		const auto IsFreeController = [&There](EControlSet Set) { return Set >= EControlSet::FirstController && Has(There, Set); };
		const bool bEnough = std::ranges::count_if(Free, IsFreeController) >= std::ranges::count_if(Own, [](const std::optional<EControlSet>& Set) { return !Set; });
		const auto Turn = [&](EControlSet Set)
		{
			constexpr int32 First = 0;
			constexpr int32 Second = 1;
			constexpr int32 Third = 2;
			constexpr int32 Last = 3;
			return IsFreeController(Set) ? Second : Set == EControlSet::Keyboard ? (bEnough ? Third : First) : Set == EControlSet::SecondKeyboard ? Third : Last;
		};
		std::ranges::stable_sort(Free, {}, Turn);
		std::vector<EControlSet> Sets;
		auto Next = Free.begin();
		for (const std::optional<EControlSet>& Set : Own)
		{
			Sets.push_back(Set ? *Set : *Next++);
		}
		return Sets;
	}

	void SettleControls(FSecondGameOptions& Options, const IShellHost& Host, int32 Count)
	{
		const std::vector<EControlSet> Sets = ControlsOf(Options, Host, Count);
		for (std::size_t Player = 0; Player < Sets.size(); ++Player)
		{
			Options.Players[Player].Controls = Sets[Player];
		}
	}

	void ChooseControls(FSecondGameOptions& Options, const IShellHost& Host, int32 Count, int32 Player, EControlSet Set)
	{
		SettleControls(Options, Host, Count);
		Options.Players[static_cast<std::size_t>(Player)].Controls = Set;
		Options.bControlsChosen = true;
		SettleControls(Options, Host, Count);
	}

	std::optional<EControlSet> PressedFor(std::span<const EControlSet> Now, int32 Player, std::optional<int32> Controller)
	{
		if (!Controller || Has(Now.first(static_cast<std::size_t>(Player) + 1), ControllerSet(*Controller)))
		{
			return std::nullopt;
		}
		return ControllerSet(*Controller);
	}
}
