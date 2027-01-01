#include "Editor/Ui/UiInput.h"

#include <algorithm>
#include <span>

namespace Carrotus::Editor
{
	namespace
	{
		struct FPressKeys
		{
			std::string_view Mouse;
			std::string_view Controller;
		};
		/** In the order of EPress. */
		constexpr std::array<FPressKeys, 3> PressKeys{FPressKeys{"LeftMouseButton", "Gamepad_FaceButton_Bottom"}, FPressKeys{"RightMouseButton", "Gamepad_FaceButton_Left"},
			FPressKeys{"MiddleMouseButton", "Gamepad_LeftThumbstick"}};

		bool Has(std::span<const std::string> Keys, std::string_view Key)
		{
			return std::ranges::find(Keys, Key) != Keys.end();
		}
	}

	void FUiInput::MoveByStick(int32 Scale)
	{
		constexpr int32 Slowest = 128;
		constexpr int32 Fastest = 1100;
		constexpr int32 Faster = 14;
		const auto Move = [&](int32 Way, int32& Speed, int32& Rest, int32& Place)
		{
			Speed = Way == 0 ? 0 : std::min(std::max(Speed, Slowest) + Faster, Fastest);
			Rest += Way * Speed * Scale;
			Place += Rest / 256;
			Rest %= 256;
		};
		Move((Has(KeysHeld, "Gamepad_LeftStick_Right") ? 1 : 0) - (Has(KeysHeld, "Gamepad_LeftStick_Left") ? 1 : 0), SpeedX, RestX, ExactX);
		Move((Has(KeysHeld, "Gamepad_LeftStick_Down") ? 1 : 0) - (Has(KeysHeld, "Gamepad_LeftStick_Up") ? 1 : 0), SpeedY, RestY, ExactY);
	}

	void FUiInput::Take(const FStepInput& Step, int32 Scale, const FBox& Whole)
	{
		KeysPressed.assign(Step.KeysPressed.begin(), Step.KeysPressed.end());
		KeysHeld.assign(Step.KeysHeld.begin(), Step.KeysHeld.end());
		Letters = Step.Typed;
		for (std::size_t Press = 0; Press < PressKeys.size(); ++Press)
		{
			const FPressKeys& Keys = PressKeys[Press];
			const bool bWasHeld = Held[Press];
			Pressed[Press] = Has(KeysPressed, Keys.Mouse) || Has(KeysPressed, Keys.Controller);
			Held[Press] = Has(KeysHeld, Keys.Mouse) || Has(KeysHeld, Keys.Controller);
			Lifted[Press] = bWasHeld && !Held[Press];
		}
		WheelTurns = static_cast<int32>(std::ranges::count(KeysPressed, "MouseScrollDown") - std::ranges::count(KeysPressed, "MouseScrollUp"));
		bShift = Has(KeysHeld, "LeftShift") || Has(KeysHeld, "RightShift");
		bControl = Has(KeysHeld, "LeftControl") || Has(KeysHeld, "RightControl");

		const bool bStick = std::ranges::any_of(KeysHeld, [](const std::string& Key) { return Key.starts_with("Gamepad_LeftStick_"); });
		const bool bMouseMoved = Step.Pointer && Step.Pointer != LastMouse;
		bByController = bStick || (bByController && !bMouseMoved);
		LastMouse = Step.Pointer;
		if (bByController)
		{
			MoveByStick(Scale);
			ExactX = std::clamp(ExactX, 0, Whole.Width * Scale - 1);
			ExactY = std::clamp(ExactY, 0, Whole.Height * Scale - 1);
		}
		else if (Step.Pointer)
		{
			ExactX = Step.Pointer->X;
			ExactY = Step.Pointer->Y;
		}
		bIsThere = bByController || Step.Pointer.has_value();
		PointerX = ExactX / Scale;
		PointerY = ExactY / Scale;
	}

	bool FUiInput::IsKeyPressed(std::string_view Key) const { return Has(KeysPressed, Key); }
	bool FUiInput::IsKeyHeld(std::string_view Key) const { return Has(KeysHeld, Key); }

	void FUiInput::ForgetKeys()
	{
		KeysPressed.clear();
		Letters.clear();
	}
}
