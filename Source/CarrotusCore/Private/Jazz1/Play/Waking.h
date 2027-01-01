#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** The last of the events whose things wake. */
	inline constexpr int32 LastWakingEvent = 0x79;
	/** Whether what an event stands for is there on a difficulty, and can wake. */
	bool IsThere(EDifficulty Difficulty, const FEvent& Event);

	/** Puts an object of an event into the level. Its place, or -1 if none is free. */
	int32 SpawnObject(FPlayContext& C, int8 Direction, int32 Y, int32 Column, int32 Event);

	/** Wakes everything around the view, as when a level starts or the player is suddenly elsewhere. */
	void WakeWindow(FPlayContext& C);
	/** Wakes what the view's last move brought near. */
	void WakeEdges(FPlayContext& C);
	/** Whether an object is of the level's own and its tile among those that are awake around a view. */
	bool IsHomeAwake(const FPlayContext& C, const FObject& Object);

	/** The solid cells of a block, the borrowed ones among them. */
	const std::array<uint8, 8>& MaskOf(const FPlayContext& C, uint8 Block);
}
