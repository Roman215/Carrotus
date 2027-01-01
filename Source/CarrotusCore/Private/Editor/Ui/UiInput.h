#pragma once

#include "Input/Actions.h"
#include "Presentation/Box.h"

#include <string>
#include <string_view>
#include <vector>

namespace Carrotus::Editor
{
	/** The mouse's buttons, or what of a controller stands for them. */
	enum class EPress : uint8
	{
		/** Chooses and paints. */
		Main,
		/** Takes away. */
		Other,
		/** Moves what is seen. */
		Middle,
	};

	/** What the player does with the editor in a step. A controller moves the pointer as a mouse does. */
	class FUiInput
	{
	public:
		/** Reads a step in pixels of the editor, so many of the display each, with room for the pointer in Whole. */
		void Take(const FStepInput& Step, int32 Scale, const FBox& Whole);

		int32 X() const { return PointerX; }
		int32 Y() const { return PointerY; }
		/** In pixels of the display. */
		int32 DisplayX() const { return ExactX; }
		int32 DisplayY() const { return ExactY; }
		/** The pointer is over the editor. */
		bool IsThere() const { return bIsThere; }
		/** A controller moves it: the editor draws it itself then. */
		bool IsByController() const { return bByController; }

		bool IsPressed(EPress Press) const { return Pressed[static_cast<std::size_t>(Press)]; }
		bool IsHeld(EPress Press) const { return Held[static_cast<std::size_t>(Press)]; }
		/** Let go in this step. */
		bool IsLifted(EPress Press) const { return Lifted[static_cast<std::size_t>(Press)]; }
		/** How often the wheel was turned towards the player, less how often away. */
		int32 Wheel() const { return WheelTurns; }

		bool HasShift() const { return bShift; }
		bool HasControl() const { return bControl; }
		bool IsKeyPressed(std::string_view Key) const;
		bool IsKeyHeld(std::string_view Key) const;
		std::string_view Typed() const { return Letters; }

		/** Somebody has answered them: nobody else is told. */
		void ForgetKeys();
		void ForgetWheel() { WheelTurns = 0; }

	private:
		/** The pointer goes the faster the longer the stick is held. */
		void MoveByStick(int32 Scale);

		int32 PointerX = 0;
		int32 PointerY = 0;
		int32 ExactX = 0;
		int32 ExactY = 0;
		/** In 256ths of a pixel of the display. */
		int32 SpeedX = 0;
		int32 SpeedY = 0;
		int32 RestX = 0;
		int32 RestY = 0;
		bool bIsThere = false;
		bool bByController = false;
		std::optional<FPointerPlace> LastMouse;
		std::array<bool, 3> Pressed{};
		std::array<bool, 3> Held{};
		std::array<bool, 3> Lifted{};
		int32 WheelTurns = 0;
		bool bShift = false;
		bool bControl = false;
		std::vector<std::string> KeysPressed;
		std::vector<std::string> KeysHeld;
		std::string Letters;
	};
}
