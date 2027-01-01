#pragma once

#include "Jazz2/Play/PlayWorld.h"

#include <algorithm>
#include <memory>
#include <vector>

namespace Carrotus::Guests
{
	/** Puts one of the second game's sets of pictures into a bank, and its sounds among the others at their numbers. */
	inline void TakeSet(int32 Number, std::shared_ptr<const Jazz2::FAnimationSet> Set, Jazz2::FAnimationBank& Bank, std::vector<Jazz2::FSample>& Samples)
	{
		Samples.resize(std::max(Samples.size(), Set->FirstSample + Set->Samples.size()));
		std::ranges::copy(Set->Samples, Samples.begin() + static_cast<std::ptrdiff_t>(Set->FirstSample));
		Bank.Add(Number, std::move(Set));
	}
}
