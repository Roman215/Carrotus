#pragma once

#include "Input/ControlBindings.h"
#include "Jazz2/Play/PlayOutput.h"
#include "Presentation/CanvasScreen.h"
#include "Shell/Script.h"

#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** What is between two levels, as another game has it: a screen of its own, which its scripts draw. */
	class ILevelWay
	{
	public:
		virtual ~ILevelWay() = default;

		/** Says which level is being read, and goes on saying so. */
		virtual TScript<> ShowLoading(std::string LevelName) = 0;
		struct FWorldToReach
		{
			/** That of a level there, by which it is known. */
			std::string Tileset;
			/** What a player calls it who has made it; empty for a world that has a name. */
			std::string Name;
		};
		/** Travels to a world if the last level was elsewhere. True where it did, and the screen is white. */
		virtual TScript<bool> Travel(FWorldToReach World, std::string LevelName) = 0;

		/** Before every step of a script, and after it. */
		virtual void BeginStep(const FStepInput& Input, const FControlBindings& Controls, int32 Width) = 0;
		virtual void EndStep() = 0;
		virtual const FCanvasScreen& Screen() const = 0;
		/** What has been asked to be heard since the last time. */
		virtual std::vector<FSoundOrder> TakeSounds() = 0;
	};
}
