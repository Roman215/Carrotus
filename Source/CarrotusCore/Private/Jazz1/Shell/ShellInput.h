#pragma once

#include "Jazz1/Menus/MenuInput.h"
#include "Jazz1/Scene/ScenePlayer.h"
#include "Shell/ControlInput.h"

namespace Carrotus::Jazz1
{
	/** What the player does in a step, as each part of the game wants to know it. */
	class FShellInput : public FControlInput
	{
	public:
		using FControlInput::FControlInput;

		/**
		 * For the menus: the keyboard's keys as the original has them, the letters that move the player besides where they
		 * are no part of a name, and a controller's buttons by what they do.
		 */
		FMenuInput ForMenus(ELetterUse Letters) const;
		FSceneInput ForScenes() const;
	};

	/** PlayKey's keys for the actions held in a level or a bonus stage, a bit for each as FStepInput has them. */
	uint32 KeysOfPlay(uint32 Held);
}
