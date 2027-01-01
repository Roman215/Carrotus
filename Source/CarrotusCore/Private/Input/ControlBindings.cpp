#include "Input/ControlBindings.h"

#include <algorithm>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace Carrotus
{
	namespace
	{
		constexpr std::string_view GamepadPrefix = "Gamepad_";

		/** An action's keys of one family, in their order. */
		std::vector<std::string> FamilyKeys(const std::vector<std::string>& Keys, EInputFamily Family)
		{
			std::vector<std::string> Kept;
			std::copy_if(Keys.begin(), Keys.end(), std::back_inserter(Kept), [Family](const std::string& Key) { return FamilyOfKey(Key) == Family; });
			return Kept;
		}
	}

	EInputFamily FamilyOfKey(std::string_view Key)
	{
		return Key.starts_with(GamepadPrefix) ? EInputFamily::Gamepad : EInputFamily::KeyboardAndMouse;
	}

	FControlBindings FControlBindings::Defaults()
	{
		FControlBindings Bindings;
		const auto Set = [&Bindings](EAction Action, std::initializer_list<const char*> Keys)
		{
			std::vector<std::string>& Bound = Bindings.Bound[static_cast<std::size_t>(Action)];
			Bound.insert(Bound.end(), Keys.begin(), Keys.end());
		};
		Set(EAction::Left, {"Left", "A", "Gamepad_DPad_Left", "Gamepad_LeftStick_Left"});
		Set(EAction::Right, {"Right", "D", "Gamepad_DPad_Right", "Gamepad_LeftStick_Right"});
		Set(EAction::Up, {"Up", "W", "Gamepad_DPad_Up", "Gamepad_LeftStick_Up"});
		Set(EAction::Down, {"Down", "S", "Gamepad_DPad_Down", "Gamepad_LeftStick_Down"});
		Set(EAction::Jump, {"LeftAlt", "J", "Gamepad_FaceButton_Bottom"});
		Set(EAction::Fire, {"SpaceBar", "L", "Gamepad_FaceButton_Left"});
		Set(EAction::NextWeapon, {"LeftControl", "K", "Gamepad_FaceButton_Top", "Gamepad_FaceButton_Right"});
		Set(EAction::Run, {"LeftShift", "RightShift", "Gamepad_RightTrigger", "Gamepad_RightShoulder"});
		Set(EAction::Weapon1, {"One"});
		Set(EAction::Weapon2, {"Two"});
		Set(EAction::Weapon3, {"Three"});
		Set(EAction::Weapon4, {"Four"});
		Set(EAction::Weapon5, {"Five"});
		Set(EAction::Weapon6, {"Six"});
		Set(EAction::Weapon7, {"Seven"});
		Set(EAction::Weapon8, {"Eight"});
		Set(EAction::Weapon9, {"Nine"});
		Set(EAction::Menu, {"Escape", "Gamepad_Special_Right"});
		Set(EAction::Pause, {"P", "Gamepad_Special_Left"});
		Set(EAction::Confirm, {"Enter"});
		Set(EAction::Cancel, {"Escape", "Q", "Gamepad_FaceButton_Right"});
		return Bindings;
	}

	FControlBindings FControlBindings::SecondKeyboard()
	{
		FControlBindings Bindings;
		constexpr std::pair<EAction, std::string_view> Keys[] = {{EAction::Up, "W"}, {EAction::Down, "S"}, {EAction::Left, "A"}, {EAction::Right, "D"},
			{EAction::Fire, "H"}, {EAction::NextWeapon, "F"}, {EAction::Jump, "G"}, {EAction::Run, "J"}};
		for (const auto& [Action, Key] : Keys)
		{
			Bindings.Bound[static_cast<std::size_t>(Action)].emplace_back(Key);
		}
		return Bindings;
	}

	bool CanShareKey(EAction First, EAction Second)
	{
		const auto PlayOnly = [](EAction Action) { return Action >= EAction::NextWeapon && Action <= EAction::Pause; };
		const auto MenuOnly = [](EAction Action) { return Action == EAction::Confirm || Action == EAction::Cancel; };
		return (PlayOnly(First) && MenuOnly(Second)) || (MenuOnly(First) && PlayOnly(Second));
	}

	std::optional<EAction> FControlBindings::ActionOf(std::string_view Key, bool bPlaying) const
	{
		const std::vector<EAction> Actions = ActionsOf(Key);
		if (Actions.empty())
		{
			return std::nullopt;
		}
		const bool bMenuFirst = Actions[0] == EAction::Confirm || Actions[0] == EAction::Cancel;
		return Actions.size() == 1 || bMenuFirst != bPlaying ? Actions[0] : Actions[1];
	}

	std::vector<EAction> FControlBindings::ActionsOf(std::string_view Key) const
	{
		std::vector<EAction> Actions;
		for (std::size_t Action = 0; Action < Bound.size(); ++Action)
		{
			if (std::find(Bound[Action].begin(), Bound[Action].end(), Key) != Bound[Action].end())
			{
				Actions.push_back(static_cast<EAction>(Action));
			}
		}
		return Actions;
	}

	void FControlBindings::SetKeys(EAction Action, const std::vector<std::string>& Keys)
	{
		std::vector<std::string>& Own = Bound[static_cast<std::size_t>(Action)];
		Own.clear();
		for (const std::string& Key : Keys)
		{
			if (!Key.empty())
			{
				Unbind(Key, Action);
				Own.push_back(Key);
			}
		}
	}

	void FControlBindings::BindFirst(EAction Action, std::string_view Key)
	{
		if (Key.empty())
		{
			return;
		}
		Unbind(Key, Action);
		std::vector<std::string>& Own = Bound[static_cast<std::size_t>(Action)];
		const EInputFamily Family = FamilyOfKey(Key);
		const auto First = std::find_if(Own.begin(), Own.end(), [Family](const std::string& Kept) { return FamilyOfKey(Kept) == Family; });
		Own.emplace(First, Key);
	}

	void FControlBindings::Rebind(EAction Action, int32 Slot, std::string_view Key)
	{
		if (Key.empty())
		{
			return;
		}
		const EInputFamily Family = FamilyOfKey(Key);
		const std::string Replaced(KeyAt(Action, Family, Slot));
		if (const std::optional<FBoundPlace> Was = FindClash(Key, Action))
		{
			if (Was->Action == Action && Replaced.empty())
			{
				// Already the action's own, in an earlier slot than the free one asked for: it stays there.
				return;
			}
			std::vector<std::string>& Keys = Bound[static_cast<std::size_t>(Was->Action)];
			std::string& Held = *KeyIn(Was->Action, Family, Was->Slot);
			if (Replaced.empty())
			{
				Keys.erase(Keys.begin() + (&Held - Keys.data()));
			}
			else
			{
				Held = Replaced;
			}
		}
		// A second place that cannot share the key with the action (one key on both the pogo and cancel, bound to fire)
		// loses it too.
		Unbind(Key, Action);
		if (std::string* Kept = KeyIn(Action, Family, Slot))
		{
			*Kept = Key;
		}
		else
		{
			Bound[static_cast<std::size_t>(Action)].emplace_back(Key);
		}
	}

	void FControlBindings::Clear(EAction Action, EInputFamily Family, int32 Slot)
	{
		if (const std::string* Key = KeyIn(Action, Family, Slot))
		{
			std::vector<std::string>& Keys = Bound[static_cast<std::size_t>(Action)];
			Keys.erase(Keys.begin() + (Key - Keys.data()));
		}
	}

	void FControlBindings::ResetFamily(EInputFamily Family)
	{
		for (std::vector<std::string>& Keys : Bound)
		{
			std::erase_if(Keys, [Family](const std::string& Key) { return FamilyOfKey(Key) == Family; });
		}
		const FControlBindings Defaults = FControlBindings::Defaults();
		for (std::size_t Action = 0; Action < Bound.size(); ++Action)
		{
			for (const std::string& Key : FamilyKeys(Defaults.Bound[Action], Family))
			{
				Bound[Action].push_back(Key);
			}
		}
	}

	std::string_view FControlBindings::KeyAt(EAction Action, EInputFamily Family, int32 Slot) const
	{
		const std::string* Key = const_cast<FControlBindings*>(this)->KeyIn(Action, Family, Slot);
		return Key != nullptr ? std::string_view(*Key) : std::string_view();
	}

	int32 FControlBindings::Count(EAction Action, EInputFamily Family) const
	{
		const std::vector<std::string>& Own = Keys(Action);
		return static_cast<int32>(std::count_if(Own.begin(), Own.end(), [Family](const std::string& Key) { return FamilyOfKey(Key) == Family; }));
	}

	std::optional<FBoundPlace> FControlBindings::Find(std::string_view Key) const
	{
		const EInputFamily Family = FamilyOfKey(Key);
		for (std::size_t Action = 0; Action < Bound.size(); ++Action)
		{
			int32 Slot = 0;
			for (const std::string& Kept : Bound[Action])
			{
				if (FamilyOfKey(Kept) != Family)
				{
					continue;
				}
				if (Kept == Key)
				{
					return FBoundPlace{static_cast<EAction>(Action), Slot};
				}
				++Slot;
			}
		}
		return std::nullopt;
	}

	std::string* FControlBindings::KeyIn(EAction Action, EInputFamily Family, int32 Slot)
	{
		int32 Seen = 0;
		for (std::string& Key : Bound[static_cast<std::size_t>(Action)])
		{
			if (FamilyOfKey(Key) == Family && Seen++ == Slot)
			{
				return &Key;
			}
		}
		return nullptr;
	}

	std::optional<FBoundPlace> FControlBindings::FindClash(std::string_view Key, EAction Action) const
	{
		const EInputFamily Family = FamilyOfKey(Key);
		for (std::size_t Each = 0; Each < Bound.size(); ++Each)
		{
			if (CanShareKey(static_cast<EAction>(Each), Action))
			{
				continue;
			}
			int32 Slot = 0;
			for (const std::string& Kept : Bound[Each])
			{
				if (FamilyOfKey(Kept) != Family)
				{
					continue;
				}
				if (Kept == Key)
				{
					return FBoundPlace{static_cast<EAction>(Each), Slot};
				}
				++Slot;
			}
		}
		return std::nullopt;
	}

	void FControlBindings::Unbind(std::string_view Key, EAction Action)
	{
		for (std::size_t Each = 0; Each < Bound.size(); ++Each)
		{
			if (!CanShareKey(static_cast<EAction>(Each), Action))
			{
				std::erase_if(Bound[Each], [Key](const std::string& Kept) { return Kept == Key; });
			}
		}
	}
}
