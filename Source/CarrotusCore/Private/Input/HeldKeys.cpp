#include "Input/HeldKeys.h"

#include <algorithm>
#include <array>

namespace Carrotus
{
	namespace
	{
		bool IsLetter(std::string_view Key)
		{
			return Key.size() == 1 && Key[0] >= 'A' && Key[0] <= 'Z';
		}

		/** Whether a key chooses something in the menus or leads out of them. */
		bool DecidesInMenus(std::string_view Key, const FControlBindings& Controls)
		{
			constexpr std::array<std::string_view, 5> Always{"Enter", "Escape", "SpaceBar", "Y", "N"};
			const std::optional<EAction> Action = Controls.ActionOf(Key, false);
			const bool bPlaysThere = FamilyOfKey(Key) == EInputFamily::Gamepad || IsLetter(Key);
			return std::ranges::find(Always, Key) != Always.end() || Action == EAction::Confirm || Action == EAction::Cancel
				|| (bPlaysThere && (Action == EAction::Jump || Action == EAction::Fire));
		}

		/** As in the originals the keyboard's own repeating counts, but what leads back does so once a press, and buttons only move on. */
		bool Repeats(std::string_view Key, const FControlBindings& Controls)
		{
			const std::optional<EAction> Action = Controls.ActionOf(Key, false);
			const bool bMoves = Action == EAction::Left || Action == EAction::Right || Action == EAction::Up || Action == EAction::Down;
			return FamilyOfKey(Key) == EInputFamily::Gamepad ? bMoves : Key != "Escape" && Action != EAction::Cancel;
		}
	}

	void FHeldKeys::Press(std::string_view Key, int32 Controller)
	{
		const FKey Pressed{std::string(Key), Controller};
		if (std::ranges::find(Down, Pressed) == Down.end())
		{
			Down.push_back(Pressed);
			Fresh.push_back({Pressed});
			LatestController = FamilyOfKey(Key) == EInputFamily::Gamepad ? std::optional(std::clamp(Controller, 0, ControllerCount - 1)) : std::nullopt;
			UsedController = LatestController.value_or(UsedController);
			Lost = {};
		}
	}

	void FHeldKeys::Repeat(std::string_view Key, int32 Controller)
	{
		const FKey Repeated{std::string(Key), Controller};
		if (std::ranges::find(Down, Repeated) != Down.end())
		{
			Fresh.push_back({Repeated, true});
		}
	}

	void FHeldKeys::Type(char Letter)
	{
		Letters += Letter;
	}

	void FHeldKeys::Release(std::string_view Key, int32 Controller)
	{
		const FKey Released{std::string(Key), Controller};
		if (std::erase(Down, Released) > 0 && std::ranges::find(Fresh, Released, &FPress::Key) != Fresh.end())
		{
			Tapped.push_back(Released);
		}
		std::erase(Spent, Released);
	}

	void FHeldKeys::Lose(int32 Controller)
	{
		for (std::vector<FKey>* const Keys : {&Down, &Spent})
		{
			std::erase_if(*Keys, [Controller](const FKey& Key) { return FamilyOfKey(Key.Name) == EInputFamily::Gamepad && Key.Controller == Controller; });
		}
		Lost.All |= 1u << Controller;
		if (LatestController == Controller)
		{
			Lost.InUse |= 1u << Controller;
			LatestController.reset();
		}
	}

	void FHeldKeys::Find(int32 Controller)
	{
		Lost.All &= ~(1u << Controller);
		Lost.InUse &= ~(1u << Controller);
	}

	void FHeldKeys::ReleaseAll()
	{
		Down.clear();
		Spent.clear();
		ReleaseTaps();
	}

	void FHeldKeys::ReleaseTaps()
	{
		Fresh.clear();
		Tapped.clear();
		Letters.clear();
	}

	FStepInput FHeldKeys::Take(const FControlBindings& Controls, bool bPlaying)
	{
		FStepInput Input;
		HeldThen.clear();
		for (const std::vector<FKey>* const Keys : {&Down, &Tapped})
		{
			for (const FKey& Key : *Keys)
			{
				if (bPlaying && std::ranges::find(Spent, Key) != Spent.end())
				{
					continue;
				}
				HeldThen.push_back(Key.Name);
				const std::optional<EAction> Action = Controls.ActionOf(Key.Name, bPlaying);
				if (!Action)
				{
					continue;
				}
				Input.Held |= FStepInput::Bit(*Action);
				if (FamilyOfKey(Key.Name) == EInputFamily::Gamepad)
				{
					Input.HeldByController[static_cast<std::size_t>(std::clamp(Key.Controller, 0, ControllerCount - 1))] |= FStepInput::Bit(*Action);
				}
			}
		}
		PressedThen.clear();
		for (const auto& [Key, bRepeated] : Fresh)
		{
			if (!bRepeated || Repeats(Key.Name, Controls))
			{
				PressedThen.push_back(Key.Name);
			}
			if (!bPlaying && DecidesInMenus(Key.Name, Controls) && std::ranges::find(Down, Key) != Down.end() && std::ranges::find(Spent, Key) == Spent.end())
			{
				Spent.push_back(Key);
			}
		}
		TypedThen.swap(Letters);
		ReleaseTaps();
		Input.KeysHeld = HeldThen;
		Input.KeysPressed = PressedThen;
		Input.LatestController = LatestController;
		Input.UsedController = UsedController;
		Input.Lost = Lost;
		Input.Typed = TypedThen;
		Input.Pointer = Pointer;
		return Input;
	}
}
