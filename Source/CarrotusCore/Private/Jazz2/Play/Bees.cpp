#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		void Flutter(FStepContext& C, int32 Index)
		{
			ShowAtTime(C, C.Object(Index), C.S.Steps / 6);
			C.Show(Index);
		}

		/** What a bee does by itself: it hums around its place, goes after a player and comes back. */
		void FlyAlone(FStepContext& C, int32 Index)
		{
			constexpr int32 ChaseTime = 0x8c;
			constexpr int32 SeesWithin = 0x10000;
			FObject& O = C.Object(Index);
			int32& Victim = O.Own[2];
			switch (O.State)
			{
			case ObjectState::Flies:
				O.Direction = O.Own[4] < -0x8000 ? -1 : 1;
				if (FGlide::Step(O))
				{
					O.State = Rests;
					O.Counter = 0;
				}
				StayDry(C, O);
				Flutter(C, Index);
				break;
			case Chases:
				FlyAfter(C, O, C.Player(Victim).X, C.Player(Victim).Y, 0x1000);
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				StayDry(C, O);
				LookAlong(O);
				Flutter(C, Index);
				if (--O.Counter < 0)
				{
					O.State = ObjectState::Flies;
					O.Counter = 0;
					FGlide::Begin(O, O.HomeX, O.HomeY);
				}
				break;
			case ObjectState::Frozen:
				MeltDry(C, Index);
				break;
			case Rests:
				++O.Counter;
				O.X = Sine(O.Counter * 8) * 0x10 + O.HomeX;
				O.Direction = (O.Counter & 0x7f) < 0x3f ? -1 : 1;
				O.Y = O.HomeY + (Sine(C.S.Steps * 8) + Cosine(O.Counter * 8) * 4) * 4;
				StayDry(C, O);
				Flutter(C, Index);
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					LookAt(O, C.Player(Seen).X);
					O.State = Chases;
					O.Counter = ChaseTime;
					Victim = Seen;
				}
				break;
			default:
				StepAsUsual(C, Index);
				break;
			}
		}

		/** One of a swarm keeps near the others, but not too near, and takes on the leader's speed. */
		void FlyInSwarm(FStepContext& C, int32 Index, int32 Leader)
		{
			constexpr int32 TooNear = 0x30;
			constexpr int32 NearEnough = 0x38;
			constexpr int32 Lost = 0x100;
			FObject& O = C.Object(Index);
			if (Leader != Index)
			{
				O.SpeedX = (C.Object(Leader).SpeedX + O.SpeedX) / 2;
				O.SpeedY = (C.Object(Leader).SpeedY + O.SpeedY) / 2;
			}
			int64 SumX = int64{O.X} + O.SpeedX;
			int64 SumY = int64{O.Y} + O.SpeedY;
			int32 Count = 1;
			for (int32 Each = 0; Each < C.S.ObjectEnd; ++Each)
			{
				const FObject& Other = C.Object(Each);
				if (Other.Behaviour != EBehaviour::BeeBoy || Each == Index)
				{
					continue;
				}
				const int32 X = Other.X - O.X;
				const int32 Y = Other.Y - O.Y;
				const int32 Square = Wrapped(int64{X / Pixel} * (X / Pixel) + int64{Y / Pixel} * (Y / Pixel));
				const int32 Distance = static_cast<int32>(std::sqrt(static_cast<double>(Square)));
				if (Distance < TooNear)
				{
					SumX += O.X - Wrapped(int64{TooNear + 1 - Distance} * X) / TooNear;
					SumY += O.Y - Wrapped(int64{TooNear + 1 - Distance} * Y) / TooNear;
				}
				else if (Distance >= NearEnough && Distance < Lost)
				{
					SumX += O.X + Wrapped(int64{Lost + NearEnough - Distance} * X) / Lost;
					SumY += O.Y + Wrapped(int64{Lost + NearEnough - Distance} * Y) / Lost;
				}
				else
				{
					continue;
				}
				++Count;
			}
			const int32 X = Wrapped(SumX) / Count;
			if (X < O.X - Pixel || X > O.X + Pixel)
			{
				O.Direction = X < O.X ? -1 : 1;
			}
			O.X = X;
			O.Y = Wrapped(SumY) / Count;
			Flutter(C, Index);
		}
	}

	void StepBee(FStepContext& C, int32 Index)
	{
		constexpr int32 BuzzSound = 0x3d;
		constexpr int32 BuzzVolume = 0x2b;
		constexpr int32 BuzzRate = 22050;
		FObject& O = C.Object(Index);
		if (O.State != ObjectState::Frozen)
		{
			C.HoldSound(O, BuzzSound, BuzzVolume, BuzzRate);
		}
		if (O.State == ObjectState::Starts)
		{
			O.State = Rests;
			return;
		}
		FlyAlone(C, Index);
	}

	void StepBeeBoy(FStepContext& C, int32 Index)
	{
		constexpr uint8 InSwarm = 0x1d;
		constexpr int32 Followers = 4;
		FObject& O = C.Object(Index);
		int32& Leader = O.Own[7];
		if (O.State == ObjectState::Starts)
		{
			O.State = InSwarm;
			if (O.Maker != ObjectMaker::Level)
			{
				return;
			}
			O.Own[2] = Followers;
			for (int32 Each = 0; Each < Followers; ++Each)
			{
				const int32 Added = AddObject(C, O.X, O.Y, Thing::BeeBoy, Index);
				if (Added > 0)
				{
					const auto Chance = [&C] { return static_cast<int32>(C.Random() & 0x7fff); };
					FObject& Bee = C.Object(Added);
					Bee.X += Chance() * 0x40;
					Bee.Y += Chance() * 0x40;
					Bee.SpeedX = Chance() * 4 - 0xfffc;
					Bee.State = InSwarm;
					Bee.SpeedY = Chance() * 2 - 0x7ffe;
				}
			}
			O.Maker = Index;
			O.State = Rests;
			return;
		}
		const auto First = std::ranges::find(C.S.Objects, EBehaviour::BeeBoy, &FObject::Behaviour);
		Leader = static_cast<int32>(First - C.S.Objects.begin());
		if (Leader == Index && O.State == InSwarm)
		{
			O.State = Rests;
		}
		if (O.State == InSwarm)
		{
			FlyInSwarm(C, Index, Leader);
			return;
		}
		FlyAlone(C, Index);
	}
}
