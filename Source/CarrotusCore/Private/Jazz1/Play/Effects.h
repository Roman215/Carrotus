#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	/** An animation number that asks for six flying pieces of it instead of the animation. */
	inline constexpr uint8 Shatters = 0x80;

	void AddEffect(FPlayContext& C, uint8 Mode, uint8 Animation, int32 Y, int32 Column);
	/** The animation that is meant by a number, which may carry that mark. */
	uint8 WithoutMark(const FPlayContext& C, uint8 Animation);
	/** Animation is a sprite's number for a piece that is one. */
	void AddPiece(FPlayContext& C, EPiece Kind, uint16 Animation, int32 SpeedX, int32 SpeedY, int32 Y, int32 Column);

	void StepEffects(FPlayContext& C);
	void StepPieces(FPlayContext& C);
}
