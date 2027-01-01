#pragma once

#include "Jazz1/Play/Annex.h"
#include "Jazz2/Play/StepContext.h"

// The first game's shots among the things of the second.
namespace Carrotus::Guests
{
	/** The last of all places for things, which the things themselves never come to: here a shot of somebody else's stands while it meets them. */
	inline int32 PlaceOfOthers(const Jazz2::FStepContext& Here) { return Here.ObjectLimit() - 1; }

	/** Whether blasts do something to it. */
	bool IsStruckByBlasts(const Jazz2::FObject& O);

	/** A shot, or what is left of one that goes off, strikes what it meets there as one of the second game's own would. Whether that is the end of it. */
	bool MeetThings(Jazz2::FStepContext& Here, int32 Maker, const Jazz1::FAnnexShot& Shot);
}
