#include "Input/ControllerKinds.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <iterator>
#include <string>

namespace Carrotus
{
	namespace
	{
		struct FButtonNames
		{
			std::string_view Key;
			/** In the order of EControllerKind. */
			std::array<std::string_view, 4> Names;
		};

		constexpr auto Buttons = std::to_array<FButtonNames>({
			{"Gamepad_FaceButton_Bottom", {"A", "Cross", "B", "A"}},
			{"Gamepad_FaceButton_Right", {"B", "Circle", "A", "B"}},
			{"Gamepad_FaceButton_Left", {"X", "Square", "Y", "X"}},
			{"Gamepad_FaceButton_Top", {"Y", "Triangle", "X", "Y"}},
			{"Gamepad_LeftShoulder", {"LB", "L1", "L", "L1"}},
			{"Gamepad_RightShoulder", {"RB", "R1", "R", "R1"}},
			{"Gamepad_LeftTrigger", {"LT", "L2", "ZL", "L2"}},
			{"Gamepad_RightTrigger", {"RT", "R2", "ZR", "R2"}},
			{"Gamepad_LeftThumbstick", {"LS", "L3", "LS", "L3"}},
			{"Gamepad_RightThumbstick", {"RS", "R3", "RS", "R3"}},
			{"Gamepad_Special_Left", {"View", "Create", "Minus", "View"}},
			{"Gamepad_Special_Right", {"Menu", "Options", "Plus", "Menu"}},
		});

		bool HasAny(std::string_view Text, std::initializer_list<std::string_view> Parts)
		{
			return std::ranges::any_of(Parts, [Text](std::string_view Part) { return Text.find(Part) != std::string_view::npos; });
		}
	}

	EControllerKind KindOfController(std::string_view Name)
	{
		std::string Small;
		std::ranges::transform(Name, std::back_inserter(Small), [](char Letter) { return static_cast<char>(std::tolower(static_cast<unsigned char>(Letter))); });
		if (HasAny(Small, {"dualsense", "dualshock", "playstation", "ps3", "ps4", "ps5"}))
		{
			return EControllerKind::PlayStation;
		}
		if (HasAny(Small, {"nintendo", "switch", "joy-con", "joycon", "pro controller"}))
		{
			return EControllerKind::Nintendo;
		}
		return HasAny(Small, {"steam"}) ? EControllerKind::SteamDeck : EControllerKind::Xbox;
	}

	EControllerKind KindNamed(EButtonNames Chosen, EControllerKind Found)
	{
		constexpr int32 First = static_cast<int32>(EButtonNames::Xbox);
		return Chosen == EButtonNames::Automatic ? Found : static_cast<EControllerKind>(static_cast<int32>(Chosen) - First);
	}

	std::string_view ButtonName(std::string_view Key, EControllerKind Kind)
	{
		const auto Button = std::ranges::find(Buttons, Key, &FButtonNames::Key);
		return Button != Buttons.end() ? Button->Names[static_cast<std::size_t>(Kind)] : std::string_view();
	}
}
