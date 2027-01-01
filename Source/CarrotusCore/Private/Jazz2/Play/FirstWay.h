#pragma once

#include "Jazz2/Play/StepContext.h"

#include <optional>

/** How players move here who do it the first game's way: the speeds they gather and lose are those of that game. */
namespace Carrotus::Jazz2
{
	/** Along the ground, in the air and under water, by the stick. */
	void SteerFirstWay(const FStepContext& C, FPlayer& P);
	/** From the ground, where a run-up makes it higher, or from something they hang on. */
	void BeginFirstJump(const FStepContext& C, FPlayer& P, bool bFromGround);
	/** The key is up: whether it was such a jump that ends early by that. */
	bool CutFirstJump(const FStepContext& C, FPlayer& P);
	/** The jump key leads upwards as the stick does. True for a leap out of the water. */
	bool SwimFirstWay(const FStepContext& C, FPlayer& P);
	/** Up or down by those rules, and how far; nothing for who stands, or is thrown by something here. */
	std::optional<int32> FallFirstWay(const FStepContext& C, FPlayer& P);
}
