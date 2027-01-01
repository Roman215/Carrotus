#pragma once

#include "Foundation/Types.h"

namespace Carrotus::Jazz1::StagePlaces
{
	/** The first row of what stands at the horizon. Above it is the sky. */
	inline constexpr int32 HorizonRow = 96;

	/** Above a row the sky is one colour, and from it on every row has its own. */
	constexpr uint8 SkyAt(int32 Row)
	{
		constexpr int32 ShadedRow = 53;
		constexpr uint8 FirstColour = 0x80;
		return Row < ShadedRow ? uint8{0} : static_cast<uint8>(FirstColour + Row - ShadedRow);
	}

	/** The player's shadow: its middle and how far it goes from there. */
	inline constexpr double ShadowColumn = 159.5;
	inline constexpr double ShadowRow = 167;
	inline constexpr double ShadowAcross = 25;
	inline constexpr double ShadowDown = 3.5;
}
