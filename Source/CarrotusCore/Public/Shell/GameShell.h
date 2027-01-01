#pragma once

#include "Foundation/Result.h"
#include "Input/Actions.h"
#include "Input/Rumble.h"
#include "Presentation/Frame.h"
#include "Presentation/ScreenFit.h"
#include "Timing/StepClock.h"

#include <optional>
#include <span>

namespace Carrotus
{
	/**
	 * A game as it runs, from its start to its end. What draws it, listens to the player and keeps its time knows no more of
	 * it than this, so that both games are run by the same.
	 */
	class IGameShell
	{
	public:
		/** Frames of sound in a second, each a sample for the left and one for the right. */
		static constexpr int32 SoundRate = 48'000;

		virtual ~IGameShell() = default;

		/** The game's pace, which can change from step to step. */
		virtual FStepRate Rate() const = 0;
		/** From the next step on it shows as much as an area of the display holds that is so large, by the player's settings. */
		virtual void SetArea(FDisplaySize Area) = 0;
		/** How many pixels of the display one of Latest covers. */
		virtual FPixelScale Scale() const = 0;

		virtual void Step(const FStepInput& Input) = 0;
		/** Keys that mean one thing in play and another in menus mean the first now. */
		virtual bool IsPlaying() const = 0;
		/** Letters are written now: a name, or a text in the editor. */
		virtual bool IsWriting() const { return false; }
		/** There is something in play that the key to run does. */
		virtual bool HasRun() const { return false; }
		/** The key to fire goes on firing while it is held: what is in hand is not for a press at a time. */
		virtual bool FiresWhileHeld() const { return false; }
		/** What the mouse does. A game has nothing for it. */
		enum class EPointer : uint8
		{
			None,
			/** It is worked with, and seen as in any other program. */
			Mouse,
			/** The same, but a controller moves another in its place. */
			Own,
		};
		/** What has a pointer is shown as it is, without what a player can choose to have done to a game's picture. */
		virtual EPointer Pointer() const { return EPointer::None; }
		/** The player has left the game. */
		virtual bool IsOver() const = 0;

		/** Makes ready what is to be shown Alpha of the way from the step before to the latest. */
		virtual void Prepare(double Alpha) = 0;
		/** What the latest step shows, and the one before where there is a way from it to the latest. */
		virtual const FFrame& Latest() const = 0;
		virtual const FFrame* Previous() const = 0;
		/** The pictures both are made of. Another number stands for another sheet. */
		virtual const FImageSheet& Sheet() const = 0;
		virtual uint32 SheetNumber() const = 0;

		/** Fills Out with the sound that comes next, left and right in turn. Any thread may ask for it. */
		virtual void RenderSound(std::span<int16> Out) = 0;

		/** How the controllers shake now. */
		virtual FRumbles Shaking() const { return {}; }

		/** Why the game cannot go on; nothing while it can. */
		virtual const std::optional<FError>& Failure() const = 0;
	};
}
