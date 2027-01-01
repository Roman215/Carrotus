#pragma once

#include "ShellInput.h"

namespace Carrotus::Jazz1
{
	/** What a player can ask for in a level or a bonus stage besides playing. */
	enum class ELevelKey : uint8
	{
		Menu,
		Pause,
		SlowMotion,
		Load,
		Save,
		/** The ground of a bonus stage, finer or coarser. */
		Detail,
		/** No music, or music again. */
		Music,
	};

	/** Such a key waits, as long as it is held, until the game looks at it. */
	class FLevelKeys
	{
	public:
		/** Who loses the controller they play with gets a pause. */
		void Step(const FShellInput& Input, bool bHasLostControls)
		{
			Step(ELevelKey::Menu, Input.IsPressed(EAction::Menu, true), Input.IsHeld(EAction::Menu));
			const bool bLosesControls = bHasLostControls && !bHadLostControls;
			bHadLostControls = bHasLostControls;
			Step(ELevelKey::Pause, Input.IsPressed(EAction::Pause, true) || bLosesControls, Input.IsHeld(EAction::Pause) || bHasLostControls);
			Step(ELevelKey::SlowMotion, Input.IsFreePressed("T"), Input.IsFreeHeld("T"));
			Step(ELevelKey::Load, Input.IsFreePressed("F5") || Input.IsFreePressed("L"), Input.IsFreeHeld("F5") || Input.IsFreeHeld("L"));
			Step(ELevelKey::Save, Input.IsFreePressed("F6") || Input.IsFreePressed("S"), Input.IsFreeHeld("F6") || Input.IsFreeHeld("S"));
			Step(ELevelKey::Detail, Input.IsFreePressed("F1"), Input.IsFreeHeld("F1"));
			Step(ELevelKey::Music, Input.IsFreePressed("M"), Input.IsFreeHeld("M"));
		}

		bool IsWaiting(ELevelKey Key) const { return (Waiting & Bit(Key)) != 0; }
		bool Take(ELevelKey Key)
		{
			const bool bWaited = IsWaiting(Key);
			Waiting &= ~Bit(Key);
			return bWaited;
		}
		void Forget() { Waiting = 0; }

	private:
		static constexpr uint32 Bit(ELevelKey Key) { return 1u << static_cast<uint32>(Key); }

		void Step(ELevelKey Key, bool bPressed, bool bHeld)
		{
			const bool bWaits = bPressed || (bHeld && IsWaiting(Key));
			Waiting = (Waiting & ~Bit(Key)) | (bWaits ? Bit(Key) : 0);
		}

		uint32 Waiting = 0;
		bool bHadLostControls = false;
	};
}
