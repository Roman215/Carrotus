#pragma once

#include "Input/Actions.h"
#include "Input/ControlBindings.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace Carrotus
{
	/** What the player does in a step, by the keys they have given to it. */
	class FControlInput
	{
	public:
		FControlInput() = default;
		FControlInput(const FStepInput& InStep, const FControlBindings& InControls) : Step(InStep), Controls(&InControls) {}

		/** Whether a key of an action has gone down since the last step. */
		CARROTUSCORE_API bool IsPressed(EAction Action, bool bPlaying) const;
		bool IsHeld(EAction Action) const { return Step.IsHeld(Action); }
		/** All that is held on one controller, as in FStepInput. */
		uint32 HeldOn(int32 Controller) const { return Step.HeldByController[static_cast<std::size_t>(Controller)]; }
		/** The same for a key by its name, unless the player has given it to something they do in play. */
		CARROTUSCORE_API bool IsFreePressed(std::string_view Key) const;
		CARROTUSCORE_API bool IsFreeHeld(std::string_view Key) const;

		std::span<const std::string> KeysPressed() const { return Step.KeysPressed; }
		std::optional<int32> LatestController() const { return Step.LatestController; }
		int32 UsedController() const { return Step.UsedController; }
		const FLostControllers& Lost() const { return Step.Lost; }
		std::span<const std::string> KeysHeld() const { return Step.KeysHeld; }
		/** As FControlBindings::ActionOf. */
		std::optional<EAction> ActionOf(std::string_view Key, bool bPlaying) const { return Controls->ActionOf(Key, bPlaying); }
		std::string_view Typed() const { return Step.Typed; }
		/** What went down in this step has been answered; what is held still is. */
		void ForgetPressed()
		{
			Step.KeysPressed = {};
			Step.Typed = {};
		}

		/** Keys that somebody else at the keyboard has given to something are not free either. */
		void KeepFor(const FControlBindings& Other) { Others = &Other; }

	protected:
		FStepInput Step;
		const FControlBindings* Controls = nullptr;

	private:
		bool IsFree(std::string_view Key) const { return !Controls->ActionOf(Key, true) && (Others == nullptr || !Others->ActionOf(Key, true)); }

		const FControlBindings* Others = nullptr;
	};
}
