#include "Shell/KeyLabels.h"

#include <algorithm>
#include <array>
#include <utility>

namespace Carrotus
{
	namespace
	{
		using FLabel = std::pair<std::string_view, std::string_view>;

		constexpr auto Labels = std::to_array<FLabel>({
			{"SpaceBar", "Space"},
			{"LeftControl", "Ctrl"},
			{"RightControl", "R Ctrl"},
			{"LeftShift", "Shift"},
			{"RightShift", "R Shift"},
			{"LeftAlt", "Alt"},
			{"RightAlt", "R Alt"},
			{"BackSpace", "Back"},
			{"CapsLock", "Caps"},
			{"NumLock", "Num Lock"},
			{"ScrollLock", "Scroll"},
			{"PageUp", "Page Up"},
			{"PageDown", "Page Dn"},
			{"Escape", "Esc"},
			{"Zero", "0"},
			{"One", "1"},
			{"Two", "2"},
			{"Three", "3"},
			{"Four", "4"},
			{"Five", "5"},
			{"Six", "6"},
			{"Seven", "7"},
			{"Eight", "8"},
			{"Nine", "9"},
			{"NumPadZero", "Num 0"},
			{"NumPadOne", "Num 1"},
			{"NumPadTwo", "Num 2"},
			{"NumPadThree", "Num 3"},
			{"NumPadFour", "Num 4"},
			{"NumPadFive", "Num 5"},
			{"NumPadSix", "Num 6"},
			{"NumPadSeven", "Num 7"},
			{"NumPadEight", "Num 8"},
			{"NumPadNine", "Num 9"},
			{"Multiply", "Num Mul"},
			{"Add", "Num +"},
			{"Subtract", "Num -"},
			{"Decimal", "Num ."},
			{"Divide", "Num Div"},
			{"Hyphen", "-"},
			{"Equals", "="},
			{"LeftBracket", "["},
			{"RightBracket", "]"},
			{"Semicolon", ";"},
			{"Apostrophe", "'"},
			{"Backslash", "Bslash"},
			{"Comma", ","},
			{"Period", "."},
			{"LeftMouseButton", "Mouse 1"},
			{"RightMouseButton", "Mouse 2"},
			{"MiddleMouseButton", "Mouse 3"},
			{"ThumbMouseButton", "Mouse 4"},
			{"ThumbMouseButton2", "Mouse 5"},
			{"MouseScrollUp", "Wheel Up"},
			{"MouseScrollDown", "Wheel Dn"},
		});

		/** A controller's directions, by the part of the name before them. */
		constexpr std::array<FLabel, 3> Directions{{
			{"Gamepad_DPad_", "D-"},
			{"Gamepad_LeftStick_", "L-"},
			{"Gamepad_RightStick_", "R-"},
		}};
	}

	std::string KeyLabel(std::string_view Key, EControllerKind Kind)
	{
		constexpr std::size_t MostLetters = 8;
		if (const std::string_view Name = ButtonName(Key, Kind); !Name.empty())
		{
			return std::string(Name);
		}
		if (const auto Label = std::ranges::find(Labels, Key, &FLabel::first); Label != Labels.end())
		{
			return std::string(Label->second);
		}
		for (const auto& [Prefix, Label] : Directions)
		{
			if (Key.starts_with(Prefix))
			{
				return std::string(Label).append(Key.substr(Prefix.size()));
			}
		}
		return std::string(Key.substr(0, MostLetters));
	}
}
