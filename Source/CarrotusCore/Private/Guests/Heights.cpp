#include "Heights.h"

#include "Jazz2/Play/PlayerState.h"

#include <algorithm>

namespace Carrotus::Guests
{
	namespace
	{
		/** Whoever rises in the second game slows down by this much a step, and never goes further than Fastest in one. */
		constexpr int32 Slows = 0x6000;
		constexpr int32 Fastest = 0x80000;

		int64 RiseOf(int32 Speed)
		{
			int64 Height = 0;
			for (int32 Left = Speed - Slows; Left > 0; Left -= Slows)
			{
				Height += std::min(Left, Fastest);
			}
			return Height;
		}

		/** A jump that begins one faster goes on for two steps more at the fastest that the first game's players rise, and a pixel each. */
		constexpr int32 HeightOfTime = 12;

		int32 HeightOfJump(int32 Speed) { return static_cast<int32>(RiseOf(Slows - Speed) >> 16); }
	}

	int32 HeightOfRise(int32 Steps, int32 FastestRise)
	{
		int32 Height = 0;
		for (int32 Speed = 1; Speed < Steps; ++Speed)
		{
			// One pixel more than the speed says, twice each.
			Height += 2 * (std::min(Speed, FastestRise) + 1);
		}
		return Height;
	}

	int32 SpeedToRise(int32 Height)
	{
		constexpr int32 Finest = 0x400;
		constexpr int32 Most = 0x200000;
		int32 Speed = 0;
		while (Speed < Most && RiseOf(Speed) < int64{Height} << 16)
		{
			Speed += Finest;
		}
		return Speed;
	}

	int32 SpeedToJump(int32 Height)
	{
		return SpeedToRise(Height) - Slows;
	}

	int32 RaisedJump(int32 Speed, int32 Times) { return -SpeedToJump(HeightOfJump(Speed) + Times * HeightOfTime); }

	int32 TimesRaised(int32 Speed)
	{
		using Jazz2::FPlayer;
		return Speed >= FPlayer::UsualJump ? 0 : (HeightOfJump(Speed) - HeightOfJump(FPlayer::UsualJump) + HeightOfTime / 2) / HeightOfTime;
	}
}
