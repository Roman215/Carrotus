#pragma once

#include "Input/Actions.h"
#include "Input/ControlBindings.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	/** The keys as they go down and up between the steps of a game, whose steps are told what is held in them. */
	class FHeldKeys
	{
	public:
		/** Controller is the number of the one the key belongs to; the keyboard and the mouse have none. */
		CARROTUSCORE_API void Press(std::string_view Key, int32 Controller = 0);
		/** The keyboard and Unreal's controllers repeat a key that is held. */
		CARROTUSCORE_API void Repeat(std::string_view Key, int32 Controller = 0);
		/** A letter or Backspace, as the keyboard's own layout has it. */
		CARROTUSCORE_API void Type(char Letter);
		CARROTUSCORE_API void Release(std::string_view Key, int32 Controller = 0);
		/** The mouse is there from now on, or elsewhere. */
		void PointAt(std::optional<FPointerPlace> Place) { Pointer = Place; }
		/** A controller is gone, and nothing is held on it any more. */
		CARROTUSCORE_API void Lose(int32 Controller);
		/** There is one with this number again. */
		CARROTUSCORE_API void Find(int32 Controller);
		/** The keys go on being held, but their releases will go elsewhere: all count as let go. */
		CARROTUSCORE_API void ReleaseAll();

		/**
		 * What the next step is told: what is held now, and what was pressed since the last one even if it is up again. It holds until
		 * the next call. A key that chose something in a menu, or led out of it, is not told of in play before it is pressed again.
		 */
		CARROTUSCORE_API FStepInput Take(const FControlBindings& Controls, bool bPlaying);

	private:
		struct FKey
		{
			std::string Name;
			int32 Controller = 0;

			bool operator==(const FKey&) const = default;
		};
		struct FPress
		{
			FKey Key;
			bool bRepeated = false;
		};

		/** Forgets all that was between two steps. */
		void ReleaseTaps();

		std::vector<FKey> Down;
		/** Those of them that have done their work in a menu. */
		std::vector<FKey> Spent;
		/** Since the last step: pressed and up again, pressed at all, repeated ones among them, and typed. */
		std::vector<FKey> Tapped;
		std::vector<FPress> Fresh;
		std::string Letters;
		std::optional<int32> LatestController;
		int32 UsedController = 0;
		FLostControllers Lost;
		std::optional<FPointerPlace> Pointer;

		/** What the latest step was told. */
		std::vector<std::string> HeldThen;
		std::vector<std::string> PressedThen;
		std::string TypedThen;
	};
}
