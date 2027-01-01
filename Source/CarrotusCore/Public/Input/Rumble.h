#pragma once

#include "Input/Actions.h"

#include <array>

namespace Carrotus
{
	/** How hard a controller's motors run, 1 being as hard as they can: the small one, which buzzes, and the large one, which shakes. */
	struct FRumble
	{
		float Small = 0.0f;
		float Large = 0.0f;

		bool operator==(const FRumble&) const = default;
	};

	/** That of each controller, by its number. */
	using FRumbles = std::array<FRumble, ControllerCount>;
}
