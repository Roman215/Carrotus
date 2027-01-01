#include "Shell/Shakes.h"

#include <algorithm>

namespace Carrotus
{
	namespace
	{
		constexpr FRumble OfHurt{0.5f, 0.7f};
		constexpr int32 HurtSteps = 20;
		constexpr FRumble OfDeath{0.7f, 1.0f};
		constexpr int32 DeathSteps = 45;
		/** Right beside whoever feels it. */
		constexpr FRumble OfBlast{0.4f, 0.9f};
		constexpr int32 BlastSteps = 28;

		FRumble Part(const FRumble& Whole, float Of) { return {Whole.Small * Of, Whole.Large * Of}; }
	}

	FRumble FShakes::FShake::Now() const
	{
		return Left > 0 ? Part(Full, static_cast<float>(Left) / static_cast<float>(Steps)) : FRumble{};
	}

	void FShakes::Feel(std::optional<int32> Controller, const FFelt& Felt)
	{
		if (!Controller)
		{
			return;
		}
		FShake& Shake = Shakes[static_cast<std::size_t>(*Controller)];
		const auto Begin = [&Shake](const FRumble& Full, int32 Steps)
		{
			if (Full.Large > Shake.Now().Large)
			{
				Shake = {Full, Steps, Steps};
			}
		};
		if (Felt.Blast > 0.0f)
		{
			Begin(Part(OfBlast, std::min(Felt.Blast, 1.0f)), BlastSteps);
		}
		if (Felt.bHurt)
		{
			Begin(OfHurt, HurtSteps);
		}
		if (Felt.bDies)
		{
			Begin(OfDeath, DeathSteps);
		}
	}

	void FShakes::Step()
	{
		for (FShake& Shake : Shakes)
		{
			Shake.Left = std::max(Shake.Left - 1, 0);
		}
	}

	FRumbles FShakes::Now() const
	{
		FRumbles All;
		std::ranges::transform(Shakes, All.begin(), &FShake::Now);
		return All;
	}
}
