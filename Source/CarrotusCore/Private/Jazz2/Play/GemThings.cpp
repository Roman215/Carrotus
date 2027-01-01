#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	/** Breaks under a stomp and lets gems out. */
	void StepGemStomp(FStepContext& C, int32 Index)
	{
		constexpr int32 Cloud = 2;
		constexpr int32 Kind = 0x11;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Walks;
			O.Frame = C.FrameAt(O.Animation, 0);
			O.Y -= 4 * Pixel;
		}
		else if (O.State == ObjectState::Defeated)
		{
			AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Ammo, Cloud));
			for (int32 Left = static_cast<int32>(C.Random() & 7) + 5; Left != 0; --Left)
			{
				const int32 Up = static_cast<int32>(C.Random() & 0xf) + 0x10;
				const int32 Aside = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
				if (const int32 Added = AddObject(C, O.X + Aside, O.Y - Up * Pixel, Thing::ThrownPickup, 0); Added > 0)
				{
					FObject& Gem = C.Object(Added);
					Gem.SpeedX = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x20;
					Gem.SpeedY = static_cast<int32>(C.Random() & 0x7fff) * -0x10;
					Gem.Own[4] = Kind;
					Gem.Class = ObjectClass::PickupSoon;
				}
			}
			DeleteObject(C, Index);
		}
		else if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
		}
	}

	/** Eight gems turning in a ring, which goes to who comes through it. */
	void StepGemRing(FStepContext& C, int32 Index)
	{
		constexpr uint8 IsTaken = 0x0e;
		constexpr int32 TakenWithin = 0x1000;
		constexpr int32 Gems = 8;
		constexpr int32 WidestRing = 500;
		constexpr int32 LeastScale = 0x32;
		FObject& O = C.Object(Index);
		int32& SinceTaken = O.Own[3];
		int32& Radius = O.Own[4];
		int32 Turn = 0;
		int32 Scale = 0;
		++O.Counter;
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Walks;
		}
		else if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		if (O.State == ObjectState::Walks)
		{
			if (const int32 Taker = FindPlayer(C, Index, TakenWithin).Index; Taker >= 0)
			{
				FPlayer& P = C.Player(Taker);
				O.State = IsTaken;
				P.Gems[0] += Gems;
				TellGems(C.World, P, P.Gems[0] - Gems, 1, O);
			}
			Turn = O.Counter * 8;
			Radius = Sine(Turn) / 0x1000 + 0x40;
			Scale = 0x50 - Sine(Turn) / 0x1000 / 2;
			O.AnimationStep = static_cast<int8>(O.Counter / 4 & 7);
		}
		else if (O.State == IsTaken)
		{
			++SinceTaken;
			Radius += SinceTaken / 8;
			Turn = O.Counter * 8 + Radius;
			if (Radius > WidestRing)
			{
				DeleteObject(C, Index);
				return;
			}
			Scale = std::max(0x50 - Sine(O.Counter * 8) / 0x2000 - SinceTaken / 2, LeastScale);
			O.AnimationStep = static_cast<int8>(O.Counter / 2 & 7);
		}
		C.ShowStep(O);
		for (int32 Each = 0; Each < Gems; ++Each, Turn += 0x80)
		{
			const int32 Angle = Turn + 0x2c0 + (O.State == ObjectState::Walks ? 0 : SinceTaken * 8);
			C.ShowTurned(Index, Sine(Turn + 0x80) * Radius / 2 + O.X, Cosine(Turn + 0x80) * Radius / 2 + O.Y, 3, Angle / 4, Scale, O.Frame, 0);
			C.Out.Pictures.back().Key = PartKey(Index, Each);
		}
	}
}
