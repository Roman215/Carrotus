#pragma once

#include "Jazz2/Play/FlyingShots.h"

namespace Carrotus::Jazz2
{
	namespace Blast
	{
		inline constexpr int32 RocketReach = 2500;
		inline constexpr int32 TntReach = 0x2400;
		inline constexpr int32 BlastSound = 0x60;
		inline constexpr int32 Loud = 0x80;
		inline constexpr uint8 FliesAfter = 0x0b;

		/** So long TNT hisses before it goes off, and its size meanwhile, of which 32 is as it is. */
		inline constexpr int32 HissSteps = 0x14;
		constexpr int32 SizeOfHiss(int32 Step)
		{
			const int32 Left = Step - 0x32;
			return (Left * Left + 0x100) / 4;
		}

		inline void BeginBlast(FStepContext& C, int32 Index, int32 Reach)
		{
			C.Object(Index).Counter = 0;
			C.Object(Index).AnimationStep = 0;
			BlastPlayers(C, Index, Reach);
		}
	}
}
