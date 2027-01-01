#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr uint16 GoldenGem = 0x16;
		constexpr uint16 SmallGem = 0x23;

		/** These two are drawn in the colours their object names. */
		bool IsDrawnAsGem(const FStepContext& C, const FObject& O)
		{
			return O.Animation == C.AnimationOf(AnimationSet::Pickups, SmallGem) || O.Animation == C.AnimationOf(AnimationSet::Pickups, GoldenGem);
		}

		void ShowAt(FStepContext& C, int32 Index, int32 Y)
		{
			const FObject& O = C.Object(Index);
			const bool bGem = IsDrawnAsGem(C, O);
			C.ShowFrame(O.X, Y, 3, O.Direction, bGem ? EDrawMode::Gem : EDrawMode::Plain, bGem ? O.Own[2] - 1 : 0, O.Frame, static_cast<uint32>(Index));
		}
	}

	int32 GravityAt(const FStepContext& C, int32 Y, int32 LessUnderWater)
	{
		return Y > C.S.WaterLevel ? C.S.Gravity / LessUnderWater : C.S.Gravity;
	}

	void PutOnGround(FStepContext& C, int32 Index)
	{
		constexpr int32 Stride = 4 * Pixel;
		FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 X = O.X + (Frame.Width / 2 + Frame.Hot.X) * Pixel;
		while (C.TestPoint(X, O.Y + (Frame.Height + Frame.Hot.Y) * Pixel) == 0)
		{
			O.Y += Stride;
			if (O.Y > C.World.BottomEnd())
			{
				return;
			}
		}
	}

	void StandOnGround(FStepContext& C, int32 Index)
	{
		constexpr int32 Above = 15 * Pixel;
		FObject& O = C.Object(Index);
		O.Y -= Above;
		O.Frame = C.FrameAt(O.Animation, 0);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 X = O.X + (Frame.Width / 2 + Frame.Hot.X) * Pixel;
		while (O.Y < C.World.BottomEnd() && C.TestPoint(X, O.Y + (Frame.Hot.Y - Frame.Cold.Y) * Pixel) == 0)
		{
			O.Y += Pixel;
		}
	}

	void Walk(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.SpeedX == 0)
		{
			O.SpeedX = C.World.Templates[O.Number].SpeedX;
		}
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		const bool bUnderWater = O.Y > C.S.WaterLevel;
		const int32 Most = bUnderWater ? 0x30000 : 0x60000;
		const int32 MostY = bUnderWater ? 0x20000 : 0x40000;
		O.SpeedX = std::clamp(O.SpeedX + O.AccelerationX / (bUnderWater ? 4 : 1), -Most, Most);
		O.SpeedY = std::clamp(O.SpeedY + O.AccelerationY / (bUnderWater ? 4 : 1), -MostY, MostY);

		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Forward = O.SpeedX < 0 ? -Pixel : Pixel;
		const int32 Half = (Frame.Width / 2 + Frame.Hot.X) * Forward;
		const int32 Whole = (Frame.Hot.X + Frame.Width) * Forward;
		const int32 Feet = (Frame.Hot.Y - Frame.Cold.Y) * Pixel;
		if (C.TestPoint(O.X + Half, O.Y + Feet) == 0)
		{
			O.AccelerationY = C.S.Gravity;
		}
		else
		{
			O.AccelerationY = 0;
			O.SpeedY = 0;
		}
		const int32 Knees = Feet - 16 * Pixel;
		const bool bGround = C.TestPoint(O.X + Whole, O.Y + Feet) != 0;
		const bool bWall = C.TestPoint(O.X + Whole, O.Y + Knees) != 0;
		if (bWall || !bGround || C.S.LastEvent == Event::StopsEnemies)
		{
			if (C.TestPoint(O.X - Whole, O.Y + Knees) != 0)
			{
				O.State = ObjectState::HemmedIn;
			}
			else if (C.S.LastEvent != Event::StopsEnemies)
			{
				O.SpeedX = -O.SpeedX;
				O.X += O.SpeedX;
			}
		}
		O.Direction = O.SpeedX < 0 ? -1 : 1;
		if ((C.S.Steps & 7) == 0)
		{
			++O.AnimationStep;
		}
		if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void Hover(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if ((C.S.Steps & 3) == 0)
		{
			C.Animate(O);
			C.ShowStep(O);
		}
		const int32 Place = O.Y / Pixel * 0x100 + O.X / Pixel;
		const int32 Time = C.S.Steps + Index * 8;
		const int32 Y = O.Y + Sine(O.Y > C.S.WaterLevel ? (Time + Place * 8) * 2 : (Place + Time) * 16) * 4;
		if (O.JustHit != 0)
		{
			--O.JustHit;
			C.ShowFrame(O.X, Y, 3, O.Direction, EDrawMode::Flat, 0x0f, O.Frame, static_cast<uint32>(Index));
			return;
		}
		ShowAt(C, Index, Y);
	}

	void Tumble(FStepContext& C, int32 Index)
	{
		constexpr int32 Drag = 0x2000;
		constexpr int32 LeastBounce = 0x4000;
		constexpr int32 HardLanding = 4 * Pixel;
		constexpr int32 LandingSound = 0x4f;

		FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Feet = (Frame.Height + 2 + Frame.Hot.Y) * Pixel;
		const bool bFree = C.TestPoint(O.X + O.SpeedX, O.Y + Feet) == 0;
		O.SpeedX = !bFree || std::abs(O.SpeedX) <= Drag ? 0 : O.SpeedX < 0 ? O.SpeedX + Drag : O.SpeedX - Drag;
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		O.SpeedY += O.AccelerationY;
		if (C.TestPoint(O.X + Frame.Hot.X * Pixel, O.Y + Feet) == 0)
		{
			O.AccelerationY = GravityAt(C, O.Y);
		}
		else
		{
			if (O.SpeedY > HardLanding && (O.Number == Thing::SilverCoin || O.Number == Thing::GoldCoin))
			{
				C.PlaySoundAt(O, LandingSound);
			}
			O.SpeedY = -(O.SpeedY / 2);
			if (std::abs(O.SpeedY) < LeastBounce)
			{
				O.SpeedY = 0;
			}
			else
			{
				O.Y += O.SpeedY;
			}
		}
		if ((C.S.Steps & 3) == 0)
		{
			C.Animate(O);
		}
		C.ShowStep(O);
		if (O.SpeedY != 0 && !IsDrawnAsGem(C, O))
		{
			C.Show(Index);
			return;
		}
		ShowAt(C, Index, O.Y + Sine(((C.S.Steps + Index * 8) & 0x3f) * 0x10) * 4);
	}

	void Vanish(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		O.Class = ObjectClass::Vanishing;
		O.Animation = O.LastAnimation;
		if (O.Animation == 0)
		{
			DeleteObject(C, Index);
			return;
		}
		if ((C.S.Steps & 7) == 0)
		{
			++O.AnimationStep;
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				DeleteObject(C, Index);
				return;
			}
		}
		else if (O.AnimationStep >= C.FrameCount(O.Animation))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void Explode(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.Class != ObjectClass::Vanishing)
		{
			O.LightType = 5;
			O.Light = 0x12;
			O.Class = ObjectClass::Vanishing;
			O.Animation = O.LastAnimation;
		}
		if (O.Animation == 0)
		{
			DeleteObject(C, Index);
			return;
		}
		++O.Counter;
		if ((O.Counter & 7) == 0)
		{
			++O.AnimationStep;
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				DeleteObject(C, Index);
				return;
			}
		}
		--O.Light;
		if (O.Light < 2)
		{
			O.LightType = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void AddIceShards(FStepContext& C, int32 Who, EShards Count)
	{
		if (Who < ObjectMaker::FirstPlayer)
		{
			FObject& O = C.Object(Who);
			O.Frozen = 0;
			ScatterIce(C, O.X, O.Y, Count);
		}
		else
		{
			FPlayer& Player = C.Player(Who - ObjectMaker::FirstPlayer);
			Player.Frozen = 0;
			ScatterIce(C, Player.X, Player.Y, Count);
		}
	}

	void ScatterIce(FStepContext& C, int32 X, int32 Y, EShards Count)
	{
		constexpr int32 BreakingSound = 0x72;
		constexpr int32 FirstShard = 0x2c;
		const uint32 Drawn = C.Random();
		for (uint32 Shards = Count == EShards::Few ? (Drawn & 7) + 6 : (Drawn & 0xf) + (Count == EShards::Some ? 0x10 : 0x20); Shards != 0; --Shards)
		{
			const int32 Up = static_cast<int32>(C.Random() & 0x7fff);
			const int32 Aside = static_cast<int32>(C.Random() & 0x7fff) - 0x3fff;
			const int32 Index = AddObject(C, X + Aside, Y - Up, Thing::Splinter, 0);
			if (Index < 1)
			{
				break;
			}
			C.Object(Index).Animation = C.AnimationOf(AnimationSet::Pickups, FirstShard + static_cast<int32>(C.Random() & 3));
		}
		C.PlaySoundAt(X, Y, BreakingSound);
	}

	void GivePoints(FStepContext& C, int32 Maker, int32 Index)
	{
		const int32 Player = Maker - ObjectMaker::FirstPlayer;
		if (Player < 0 || Player >= MostPlayers || Index >= C.ObjectLimit() || C.World.IsVersus())
		{
			return;
		}
		FObject& O = C.Object(Index);
		if (O.Points != 0)
		{
			C.Player(Player).Score += O.Points;
			AddPoints(C, O.X, O.Y, O.Points);
			O.Points = 0;
		}
	}

	void PlayTakingSound(FStepContext& C, int32 X, int32 Y)
	{
		constexpr int32 TakingSound = 0x8a;
		constexpr int32 LongAgo = 140;
		constexpr int32 Lowest = 0x3e99;
		constexpr int32 Highest = 0x6d92;
		FTakingSound& Sound = C.S.TakingSound;
		if (C.S.Steps - Sound.LastStep > LongAgo)
		{
			Sound.Rate = Lowest;
			Sound.bClimbs = true;
		}
		Sound.LastStep = C.S.Steps;
		Sound.Rate = Sound.Rate * (Sound.bClimbs ? 0x10f39 : 0xe412) / Pixel;
		if (Sound.bClimbs && Sound.Rate > Highest)
		{
			Sound.Rate = Highest;
			Sound.bClimbs = false;
		}
		else if (!Sound.bClimbs && Sound.Rate < Lowest)
		{
			Sound.Rate = Lowest;
			Sound.bClimbs = true;
		}
		C.PlaySoundAt(X, Y, TakingSound, 0x3f, Sound.Rate);
	}
}
