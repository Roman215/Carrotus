#include "Timing/StepClock.h"

#include <algorithm>

namespace Carrotus
{
	int32 FStepClock::Advance(int64 Nanoseconds)
	{
		Gone += std::clamp<int64>(Nanoseconds, 0, LongestWait) * Rate.Steps;
		const int64 Steps = Gone / UnitsPerStep();
		Gone %= UnitsPerStep();
		return static_cast<int32>(Steps);
	}

	double FStepClock::FractionToNext() const
	{
		return static_cast<double>(Gone) / static_cast<double>(UnitsPerStep());
	}

	void FStepClock::SetRate(FStepRate InRate)
	{
		if (InRate == Rate)
		{
			return;
		}
		const double Fraction = FractionToNext();
		Rate = InRate;
		Gone = static_cast<int64>(Fraction * static_cast<double>(UnitsPerStep()));
	}
}
