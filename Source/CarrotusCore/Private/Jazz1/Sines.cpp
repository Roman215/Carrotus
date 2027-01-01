#include "Jazz1/Sines.h"

#include <array>
#include <cmath>
#include <numbers>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 AnglesPerCircle = 1024;

		std::array<int16, AnglesPerCircle> MakeSines()
		{
			std::array<int16, AnglesPerCircle> Sines{};
			for (std::size_t Angle = 0; Angle < Sines.size(); ++Angle)
			{
				Sines[Angle] = static_cast<int16>(
					std::lround(std::sin(static_cast<double>(Angle) * 2.0 * std::numbers::pi / AnglesPerCircle) * 32767.0));
			}
			return Sines;
		}
	}

	int16 FullSine(int32 Angle)
	{
		static const std::array<int16, AnglesPerCircle> Sines = MakeSines();
		return Sines[static_cast<std::size_t>(Angle & (AnglesPerCircle - 1))];
	}
}
