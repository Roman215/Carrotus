#include "Jazz1/Bonus/BonusColours.h"

#include "Jazz1/Picture/Shades.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 MostShade = 0x3f;
		constexpr std::size_t RingSize = 16;
		constexpr std::array<std::size_t, 5> Rings{0x70, 0xc0, FBonusWorld::GuestColours, 0xe0, 0xf0};
	}

	void FBonusColours::Begin(const FBonusWorld& World)
	{
		Stage = World.Ground.Colours;
		Live.fill({});
		Screen = Live;
		bFades = false;
		bHasGuest = World.bHasGuest;
	}

	void FBonusColours::GoRound(std::size_t First)
	{
		for (std::size_t Place = 0; Place < RingSize; ++Place)
		{
			// The last takes the first's place when that has gone on already: one colour is lost the first time.
			Live[First + Place] = Live[First + (Place + 1) % RingSize];
			if (!bFades)
			{
				Screen[First + Place] = Live[First + Place];
			}
		}
	}

	void FBonusColours::Fade(const FBonusState& State, uint16 Step)
	{
		const int32 Share = 0x100 / State.FadeLength * Step & 0xff;
		for (std::size_t Number = 0; Number < Screen.size(); ++Number)
		{
			for (std::size_t Part = 0; Part < 3; ++Part)
			{
				Screen[Number][Part] = MixedShade(Live[Number][Part], Goal[Number][Part], Share);
			}
		}
	}

	void FBonusColours::Step(const FBonusState& State, bool bGoesOn)
	{
		if (State.FadeStep == 1)
		{
			bFades = true;
			constexpr FColour White{MostShade, MostShade, MostShade};
			Goal = Stage;
			if (State.FadeTo != EBonusFade::ToStage)
			{
				Goal.fill(State.FadeTo == EBonusFade::ToWhite ? White : FColour{});
			}
		}
		if (bGoesOn)
		{
			for (const std::size_t Ring : Rings)
			{
				if (Ring != FBonusWorld::GuestColours || !bHasGuest)
				{
					GoRound(Ring);
				}
			}
		}
		if (!bFades)
		{
			return;
		}
		Fade(State, static_cast<uint16>(State.FadeStep - 1));
		if (!State.bFades)
		{
			bFades = false;
			Live = Goal;
			if (!bGoesOn)
			{
				Screen = Goal;
			}
		}
	}

	FColourSet FBonusColours::Shown() const
	{
		return InFullShades(Screen);
	}
}
