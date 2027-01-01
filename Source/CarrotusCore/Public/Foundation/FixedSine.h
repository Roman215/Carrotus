#pragma once

#include "Foundation/Types.h"

namespace Carrotus
{
	/** 65536 times the sine of an angle of 1024 to the circle. */
	CARROTUSCORE_API int32 Sine(int32 Angle);
	inline int32 Cosine(int32 Angle)
	{
		return Sine(Angle + 0x100);
	}
}
