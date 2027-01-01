#include "Jazz2/Play/Enemies.h"

namespace Carrotus::Jazz2
{
	void StepTubeTurtle(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Hovers;
			O.Counter = static_cast<int32>(C.Random() & 0xff);
			return;
		}
		if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
			C.Show(Index);
			return;
		}
		if (O.State != ObjectState::Hovers)
		{
			StepAsUsual(C, Index);
			return;
		}
		constexpr int32 FastestFall = 4 * Pixel;
		const int32 Afloat = C.S.WaterLevel - 8 * Pixel;
		bool bMoves = false;
		if (O.Y < C.S.WaterLevel - 12 * Pixel)
		{
			O.SpeedY = std::min(O.SpeedY + C.S.Gravity, FastestFall);
			bMoves = C.TestPoint(O.X, O.Y + 14 * Pixel) == 0;
		}
		else if (O.Y > C.S.WaterLevel - 4 * Pixel)
		{
			O.SpeedY -= C.S.Gravity / 8;
			bMoves = C.TestPoint(O.X, O.Y + O.SpeedY) == 0;
		}
		else
		{
			O.Y = Afloat;
		}
		if (bMoves)
		{
			O.Y += O.SpeedY;
		}
		else
		{
			O.SpeedY = 0;
		}
		if (std::abs(O.Y - Afloat) < 4 * Pixel)
		{
			O.SpeedX = Sine((O.Counter & 0xff) * 4);
			O.X += O.SpeedX;
			O.Direction = O.SpeedX < 0 ? -1 : 1;
		}
		++O.Counter;
		ShowAtTime(C, O, O.Counter / 8);
		C.Show(Index);
	}

	void StepFish(FStepContext& C, int32 Index)
	{
		constexpr uint8 Bites = 0x16;
		constexpr uint8 TurnsBack = 0x1d;
		constexpr int32 Mouth = 0;
		constexpr int32 Swims = 1;
		constexpr int32 SeesWithin = 0x6400;
		constexpr int32 LooksAfter = 0x118;
		constexpr int32 BiteTime = 100;
		constexpr int32 WayBack = 0x40;
		constexpr int32 Below = 64 * Pixel;
		FObject& O = C.Object(Index);
		int32& GoesX = O.Own[3];
		int32& GoesY = O.Own[4];
		const auto ShowNext = [&](int32 Mask)
		{
			if ((++O.Counter & Mask) == 0)
			{
				C.Animate(O);
			}
			C.ShowStep(O);
			C.Show(Index);
		};
		const auto Swim = [&]
		{
			O.X += GoesX;
			O.Y += GoesY;
		};
		const auto StayInWater = [&] { O.Y = std::max(O.Y, C.S.WaterLevel); };
		const auto Aim = [&](int32 X, int32 Y)
		{
			GoesX = (X - O.X) / 64;
			GoesY = (Y - O.Y) / 64;
			O.Direction = GoesX < 0 ? -1 : 1;
			O.Counter = 0;
		};
		switch (O.State)
		{
		case ObjectState::Starts:
		case EnemyState::Waits:
			if (O.Y > C.S.WaterLevel)
			{
				O.State = ObjectState::Hovers;
			}
			ShowNext(0xf);
			break;
		case ObjectState::Hovers:
			O.X = Sine(O.Counter) * 0x40 + O.HomeX;
			O.Y = Cosine(O.Counter * 2) * 0x40 + O.HomeY;
			StayInWater();
			O.Direction = ((O.Counter + 0x100) & 0x3ff) < 0x200 ? 1 : -1;
			O.Animation = C.AnimationOf(AnimationSet::Fish, Swims);
			ShowNext(7);
			if (O.Counter > LooksAfter)
			{
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					O.Own[2] = Seen;
					O.State = Bites;
					Aim(C.Player(Seen).X, C.Player(Seen).Y);
					ChangeTo(C, O, AnimationSet::Fish, Mouth);
				}
			}
			break;
		case Bites:
			Swim();
			StayInWater();
			ShowNext(7);
			if (O.Counter >= BiteTime)
			{
				O.State = TurnsBack;
				Aim(O.HomeX, O.HomeY + Below);
				ChangeTo(C, O, AnimationSet::Fish, Swims);
			}
			break;
		case TurnsBack:
			Swim();
			ShowNext(7);
			if (O.Counter >= WayBack)
			{
				O.State = ObjectState::Hovers;
				O.Counter = 0;
				O.AnimationStep = 0;
			}
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	void StepBubbler(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		int32& Luck = O.Own[2];
		switch (O.State)
		{
		case ObjectState::Starts:
			O.Y += 16 * Pixel;
			Luck = C.EventParameter(TileOf(O.X), TileOf(O.Y), 0, 4);
			O.State = EnemyState::Waits;
			break;
		case EnemyState::Waits:
			if (C.S.WaterLevel < O.Y + 10 * Pixel && static_cast<int32>(C.Random() & 0xf) <= Luck)
			{
				if (const int32 Bubble = AddObject(C, O.X, O.Y, Thing::Breath, 0); Bubble > 0 && (C.Random() & 1) != 0)
				{
					C.Object(Bubble).AnimationStep = static_cast<int8>((C.Random() & 1) + 1);
				}
			}
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}
}
