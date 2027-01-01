#pragma once

#include "Jazz2/Play/PlayWorld.h"

#include <vector>

namespace Carrotus::Guests
{
	/** Finds the pictures and animations of one bank in another that has some of the same sets, but loaded them in another order. */
	class FSameSets
	{
	public:
		FSameSets() = default;
		FSameSets(const Jazz2::FAnimationBank& From, const Jazz2::FAnimationBank& To);

		/** 0 for one of a set that the other bank does not have. */
		int32 Frame(int32 Number) const { return At(Frames, Number); }
		int32 Animation(int32 Number) const { return At(Animations, Number); }

	private:
		static int32 At(const std::vector<int32>& There, int32 Number)
		{
			return Number >= 0 && static_cast<std::size_t>(Number) < There.size() ? There[static_cast<std::size_t>(Number)] : 0;
		}

		std::vector<int32> Frames;
		std::vector<int32> Animations;
	};
}
