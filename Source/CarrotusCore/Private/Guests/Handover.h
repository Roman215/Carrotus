#pragma once

#include "Guests/Blows.h"
#include "Jazz1/Play/Guest.h"
#include "Jazz1/Play/PlayState.h"
#include "Jazz2/Play/StepContext.h"

// What the things of the first game do to a rabbit of the second, whichever game's level they meet in.
namespace Carrotus::Guests
{
	/** Whether a kick or a stomp is under way. */
	bool IsStriking(const Jazz2::FPlayer& P);
	/** Step is one of the rabbit's own game. */
	Jazz1::EGuestTouch TouchOf(FBlows& Blows, const Jazz2::FPlayer& P, int32 Object, bool bInIce, int32 Step);

	/** Belts, fans and winds push the player who is there. */
	void PushAlong(Jazz2::FPlayer& P, const Jazz1::FPlayer& Now, uint16 Step);
	/** What has pushed them no longer does. */
	void EndPush(Jazz2::FPlayer& P);
	/** Up as high as the first game's Jazz goes who is thrown with this speed. */
	void ThrowUp(Jazz2::FPlayer& P, int32 Steps, int32 Now);
	/** Something carries them, which they know by the number By, or no longer does. */
	void Carry(Jazz2::FPlayer& P, bool bCarried, int32 By);

	/** Whether somebody has a word of their own for it. Jazz is Jazz in both games: he eats as in the one he comes from, and the second has no cheer of his. */
	bool HasWord(int32 Character, Jazz1::EGuestWord Word);
	void SayWord(Jazz2::FStepContext& C, const Jazz2::FPlayer& P, Jazz1::EGuestWord Word);

	/** Whole pixels, away from none at all: what moves is seen to move. */
	int16 PixelsOf(int32 Speed);
}
