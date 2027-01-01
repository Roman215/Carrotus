#pragma once

#include "Settings/PlayerSettings.h"
#include "Shell/ControlInput.h"

#include <span>

namespace Carrotus
{
	/**
	 * What one of several players at one machine holds down, by what each of them plays with: a bit for each action, as
	 * FStepInput has them. Whoever plays alone has the keyboard and every controller.
	 */
	uint32 HeldBy(const FControlInput& Input, const FControlBindings& SecondKeyboard, std::span<const EControlSet> Sets, std::size_t Player);

	/** Whether one of them plays with a controller that is gone. Whoever plays alone may have used another one. */
	bool HasLostControls(const FControlInput& Input, std::span<const EControlSet> Sets);

	/** The controller one of them plays with, if any. Whoever plays alone has the one used last in their hands, unless a key of the keyboard or the mouse came after. */
	std::optional<int32> ControllerOf(const FControlInput& Input, std::span<const EControlSet> Sets, std::size_t Player);

	/** Whether two of them share a keyboard. */
	bool ShareKeyboard(std::span<const EControlSet> Sets);
}
