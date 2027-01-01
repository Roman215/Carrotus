#include "Foundation/FixedSine.h"

#include <array>
#include <cmath>
#include <numbers>

namespace Carrotus
{
	namespace
	{
		constexpr std::size_t Angles = 1024;

		std::array<int32, Angles> MakeSines()
		{
			std::array<int32, Angles> Sines{};
			for (std::size_t Angle = 0; Angle < Angles; ++Angle)
			{
				Sines[Angle] = static_cast<int32>(65536.0 * std::sin(static_cast<double>(Angle) * std::numbers::pi / 512.0));
			}
			return Sines;
		}

		const std::array<int32, Angles> Sines = MakeSines();
	}

	int32 Sine(int32 Angle)
	{
		return Sines[static_cast<uint32>(Angle) % Angles];
	}
}
