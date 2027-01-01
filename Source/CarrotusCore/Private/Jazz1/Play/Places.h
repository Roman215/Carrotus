#pragma once

#include "Jazz1/Play/PlayContext.h"

namespace Carrotus::Jazz1
{
	inline constexpr int32 ViewAbovePlayer = 0x4e;
	/** The steps in which the level's colours come. */
	inline constexpr uint16 FadeInLength = 0x1f;

	inline void PlaceView(FCamera& Camera, int32 X, int32 Y)
	{
		Camera.X = static_cast<int16>(X);
		Camera.Column = static_cast<int16>(static_cast<uint16>(X) >> 2);
		Camera.Y = static_cast<int16>(Y);
	}

	inline void PlacePlayer(FPlayer& Player, const FPoint& Place)
	{
		Player.X = Place.X;
		Player.Column = static_cast<int16>(static_cast<uint16>(Place.X) >> 2);
		Player.Y = Place.Y;
	}
}
