#pragma once

#include "Foundation/Types.h"

#include <string_view>

namespace Carrotus
{
	/** Whose buttons a controller has, by what is printed on them. */
	enum class EControllerKind : uint8
	{
		Xbox,
		PlayStation,
		Nintendo,
		SteamDeck,
	};

	/** Whose names the port calls a controller's buttons by: those of the controller in use, or always the same. */
	enum class EButtonNames : uint8
	{
		Automatic,
		Xbox,
		PlayStation,
		Nintendo,
		SteamDeck,
	};

	/** By the name its driver gives it. One that tells nothing has an Xbox controller's buttons, as most for a PC do. */
	CARROTUSCORE_API EControllerKind KindOfController(std::string_view Name);
	/** What the player has chosen; Found is the kind of the controller in use. */
	CARROTUSCORE_API EControllerKind KindNamed(EButtonNames Chosen, EControllerKind Found);
	/** What the button that a controller has at a key's place is called on one of a kind; empty for what is called the same on all of them. */
	CARROTUSCORE_API std::string_view ButtonName(std::string_view Key, EControllerKind Kind);
}
