#pragma once

#include "Foundation/Colour.h"

namespace Carrotus::Jazz1
{
	/** The game's shades, from 0 to 63, as a screen of 256 shades shows them. */
	inline FColourSet InFullShades(FColourSet Shades)
	{
		for (FColour& Colour : Shades)
		{
			for (uint8& Part : Colour)
			{
				Part = static_cast<uint8>(Part << 2 | Part >> 4);
			}
		}
		return Shades;
	}

	/** A shade on its way to another, Share 256ths of it gone. */
	inline uint8 MixedShade(uint8 Start, uint8 Goal, int32 Share)
	{
		return static_cast<uint8>(Start + (Goal < Start ? -((Start - Goal) * Share >> 8) : (Goal - Start) * Share >> 8));
	}
}
