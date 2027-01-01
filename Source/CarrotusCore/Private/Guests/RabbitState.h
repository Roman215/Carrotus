#pragma once

#include "Jazz1/Play/PlayState.h"
#include "Jazz2/Play/PlayerState.h"

namespace Carrotus::Guests
{
	/** How long a rabbit staggers from a blow. */
	inline constexpr int32 HurtTime = 0x46;

	/** Stands for a platform or bridge of the first game that carries a rabbit: no thing of the second has this number. */
	inline constexpr int32 OnLevelsOwn = 0x3fff;

	/** Which of two keys is down: -1, 1, or 0 for none and for both. */
	inline int32 SideOf(const Jazz1::FPlayState& Play, uint16 Less, uint16 More)
	{
		return ((Play.KeysDown & More) != 0 ? 1 : 0) - ((Play.KeysDown & Less) != 0 ? 1 : 0);
	}

	/** Nothing goes on of what a rabbit has begun by the rules of its game. */
	inline void LetGo(Jazz2::FPlayer& P)
	{
		P.Stomp = Jazz2::FPlayer::NoStomp;
		P.Special = 0;
		P.Spring = 0;
		P.CopterTime = 0;
		P.Dash = 0;
		P.StandsOn = 0;
	}
}
