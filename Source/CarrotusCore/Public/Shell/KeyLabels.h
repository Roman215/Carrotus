#pragma once

#include "Input/ControllerKinds.h"

#include <string>
#include <string_view>

namespace Carrotus
{
	/**
	 * A key or button, by the engine's name, as a page of controls shows it: in eight letters at most, and signs only where the first
	 * game's letters have them. A controller's buttons have the names that a kind of controller has for them; its D-pad is "D-Up" and
	 * its sticks "L-Up" and "R-Up" on all.
	 */
	CARROTUSCORE_API std::string KeyLabel(std::string_view Key, EControllerKind Kind = EControllerKind::Xbox);
}
