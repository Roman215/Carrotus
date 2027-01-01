#include "Jazz2/Play/StepContext.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	int32 AngleOf(int32 X, int32 Y)
	{
		// The original's pi is a little too large, which counts where an angle would come out even.
		constexpr double RoundedPi = 3.141592654;
		return static_cast<int32>(std::atan2(static_cast<double>(Y), static_cast<double>(X)) * (1.0 / RoundedPi) * 512.0);
	}
}
