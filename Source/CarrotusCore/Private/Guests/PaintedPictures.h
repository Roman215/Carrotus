#pragma once

#include "Jazz2/Formats/AnimationLibrary.h"
#include "Presentation/Box.h"

#include <vector>

/** Pictures of the first game on their way to the second. */
namespace Carrotus::Guests
{
	/** Where nothing is painted. */
	inline constexpr int32 Clear = -1;

	/** Its place from where it is shown, and its numbers or Clear. */
	struct FPainted
	{
		FBox Box;
		std::vector<int16> Pixels;
	};

	/** Without the edges in which nothing is painted. */
	FPainted Trimmed(const FPainted& Painted);
	/** Two in one, the second over the first. */
	FPainted OnTop(const FPainted& Below, const FPainted& Above);
	/** Every pixel becomes four. */
	FPainted Doubled(const FPainted& Painted);
	/** What points to the right points upwards. */
	FPainted TurnedUp(const FPainted& Painted);
	/** Adds a sprite to a set as the second game keeps them: rows of runs of pixels and gaps. */
	Jazz2::FSprite Pack(const FPainted& Painted, std::size_t FirstNumber, Jazz2::FAnimationSet& Set);
}
