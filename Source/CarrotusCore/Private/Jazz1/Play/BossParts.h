#pragma once

#include "Jazz1/Play/ObjectAct.h"

/** What several of the big ones do. They count the steps of a phase in E and keep the phase in F. */
namespace Carrotus::Jazz1
{
	/** The height of the figure that stands: animation 1 in every level that has one of these. */
	int32 StandingY(const FObjectAct& Act);
	void NextPhase(FObject& Object, uint8 Phase);
	void AdvanceEvery(FObjectAct& Act, uint32 Steps);
	/** The picture shakes while C counts down from a landing. */
	void ShakeWhileLanding(FObjectAct& Act, uint16 Range);
	/** Throws the first pictures of an animation about, from somewhere in the body. */
	void ThrowPieces(FObjectAct& Act, int32 Animation, int32 Count, int32 Column, int32 Y);
}
