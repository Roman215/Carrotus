#pragma once

#include "Foundation/Types.h"
#include "Input/Actions.h"

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	/** The devices a key belongs to. */
	enum class EInputFamily : uint8
	{
		KeyboardAndMouse,
		Gamepad,
	};

	/** How many keys of each family the controls page shows an action with, and rebinds. */
	inline constexpr int32 ControlSlots = 2;

	/** The devices a key (by the engine's name) belongs to: a gamepad's keys are named Gamepad_. */
	CARROTUSCORE_API EInputFamily FamilyOfKey(std::string_view Key);

	/**
	 * Whether two actions may share a key: one used only in play (the weapons, the menu, the pause), the other only in menus
	 * (confirm, cancel). The moves, jump and fire are used in both, and share a key with nothing.
	 */
	CARROTUSCORE_API bool CanShareKey(EAction First, EAction Second);

	/** Where a key is bound: the action, and its place among that action's keys of its family. */
	struct FBoundPlace
	{
		EAction Action = EAction::Left;
		int32 Slot = 0;

		bool operator==(const FBoundPlace&) const = default;
	};

	/**
	 * The keys bound to each action, by the engine's names for them. A key does one thing at a time: it belongs to one
	 * action, or to two that can share it (CanShareKey), one for play and one for menus.
	 */
	class FControlBindings
	{
	public:
		/**
		 * The port's defaults: the arrows or W A S D, and the D-pad or the left stick, to move; Alt, J or the bottom face
		 * button to jump; Space, L or the left face button to fire; Shift or the right trigger to run; Ctrl, K or the top face
		 * button for the next weapon, and 1 to 9 for each of them; Escape or Start for the menu, P or Back to pause; Enter to confirm; Escape, Q or the right face button
		 * to cancel, which in play is the next weapon too. The first game's own keys come first.
		 */
		CARROTUSCORE_API static FControlBindings Defaults();
		/** What a second player at the same keyboard has, by the second game's own: W S A D to move, G to jump, H to fire, J to run, F for the next weapon. */
		CARROTUSCORE_API static FControlBindings SecondKeyboard();

		const std::vector<std::string>& Keys(EAction Action) const { return Bound[static_cast<std::size_t>(Action)]; }

		/**
		 * The action a key does; none when it is free. Of two actions sharing it, the one used in play while bPlaying,
		 * else the one used in menus.
		 */
		CARROTUSCORE_API std::optional<EAction> ActionOf(std::string_view Key, bool bPlaying = false) const;

		/** Every action a key is bound to: none, one, or two that share it. */
		CARROTUSCORE_API std::vector<EAction> ActionsOf(std::string_view Key) const;

		/** Every key bound to an action, replacing its keys; each is taken off what else held it and cannot share it. */
		CARROTUSCORE_API void SetKeys(EAction Action, const std::vector<std::string>& Keys);

		/** Binds a key to an action ahead of its other keys of the key's family, taking it off what cannot share it. */
		CARROTUSCORE_API void BindFirst(EAction Action, std::string_view Key);

		/**
		 * Binds a key to an action as the Slot-th of its family's keys there (after them when Slot is past the last).
		 * Where the key held a place that cannot share it, that place takes the key it replaces, or just loses it when the
		 * slot was free; where it was the action's own in another slot, the two change places. A place that can share
		 * it keeps it.
		 */
		CARROTUSCORE_API void Rebind(EAction Action, int32 Slot, std::string_view Key);

		/** Takes the Slot-th key of a family off an action; nothing when it has fewer. */
		CARROTUSCORE_API void Clear(EAction Action, EInputFamily Family, int32 Slot);

		/** The keys of a family put back as the defaults have them, the other family's kept. */
		CARROTUSCORE_API void ResetFamily(EInputFamily Family);

		/** The Slot-th key of a family bound to an action, empty when it has fewer. */
		CARROTUSCORE_API std::string_view KeyAt(EAction Action, EInputFamily Family, int32 Slot) const;

		/** How many keys of a family are bound to an action. */
		CARROTUSCORE_API int32 Count(EAction Action, EInputFamily Family) const;

		/** Where a key is bound (the first place, of two sharing it); none when it is free. */
		CARROTUSCORE_API std::optional<FBoundPlace> Find(std::string_view Key) const;

		bool operator==(const FControlBindings&) const = default;

	private:
		/** The Slot-th key of a family bound to an action, null when it has fewer. */
		std::string* KeyIn(EAction Action, EInputFamily Family, int32 Slot);

		/** Where a key is bound to Action itself, or to an action that cannot share it with Action. */
		std::optional<FBoundPlace> FindClash(std::string_view Key, EAction Action) const;

		/** Takes a key off every action that cannot share it with Action. */
		void Unbind(std::string_view Key, EAction Action);

		std::array<std::vector<std::string>, ActionCount> Bound;
	};
}
