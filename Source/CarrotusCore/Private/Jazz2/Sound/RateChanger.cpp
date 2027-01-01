#include "Jazz2/Sound/RateChanger.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <vector>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::size_t Phases = 512;
		constexpr std::size_t Taps = FRateChanger::Taps;

		/** How much each frame around a place counts, for so many places between two frames and the one after them. */
		using FWeights = std::array<std::array<float, Taps>, Phases + 1>;

		FWeights MakeWeights()
		{
			constexpr double Half = Taps / 2.0;
			// A little under half the rate, so that what would come back mirrored is gone.
			constexpr double Kept = 0.94;
			FWeights Weights{};
			for (std::size_t Phase = 0; Phase <= Phases; ++Phase)
			{
				double Sum = 0;
				std::array<double, Taps> Row{};
				for (std::size_t Tap = 0; Tap < Taps; ++Tap)
				{
					const double Away = static_cast<double>(Tap) - (Half - 1) - static_cast<double>(Phase) / Phases;
					const double Angle = std::numbers::pi * Away;
					const double Wave = std::abs(Away) < 1e-9 ? Kept : std::sin(Angle * Kept) / Angle;
					const double Window = std::abs(Away) >= Half ? 0 : 0.42 + 0.5 * std::cos(Angle / Half) + 0.08 * std::cos(2 * Angle / Half);
					Row[Tap] = Wave * Window;
					Sum += Row[Tap];
				}
				std::ranges::transform(Row, Weights[Phase].begin(), [Sum](double Weight) { return static_cast<float>(Weight / Sum); });
			}
			return Weights;
		}

		const FWeights& Weights()
		{
			static const std::vector<FWeights> Made(1, MakeWeights());
			return Made.front();
		}
	}

	FRateChanger::FRateChanger(int32 InFrom, int32 InTo) : From(InFrom), To(InTo), Behind(InTo)
	{
		Weights();
	}

	void FRateChanger::Give(int16 Left, int16 Right)
	{
		std::ranges::copy(Frames.begin() + 1, Frames.end(), Frames.begin());
		Frames.back() = {static_cast<float>(Left), static_cast<float>(Right)};
		Behind -= To;
	}

	void FRateChanger::Take(std::span<int16, 2> Out)
	{
		const float Where = static_cast<float>(Behind) * static_cast<float>(Phases) / static_cast<float>(To);
		const auto Phase = std::min(static_cast<std::size_t>(Where), Phases - 1);
		const float Share = Where - static_cast<float>(Phase);
		const std::array<float, Taps>& Here = Weights()[Phase];
		const std::array<float, Taps>& Next = Weights()[Phase + 1];
		std::array<float, 2> Sums{};
		for (std::size_t Tap = 0; Tap < Taps; ++Tap)
		{
			const float Weight = Here[Tap] + (Next[Tap] - Here[Tap]) * Share;
			Sums[0] += Frames[Tap][0] * Weight;
			Sums[1] += Frames[Tap][1] * Weight;
		}
		std::ranges::transform(Sums, Out.begin(), [](float Value) { return static_cast<int16>(std::lround(std::clamp(Value, -32768.0f, 32767.0f))); });
		Behind += From;
	}
}
