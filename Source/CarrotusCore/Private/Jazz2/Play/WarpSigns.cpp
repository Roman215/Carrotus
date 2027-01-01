#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	/** The coin that turns above a warp and says what it costs. Whoever touches it is warped. */
	void StepWarp(FStepContext& C, int32 Index)
	{
		constexpr int32 Reach = 0x400;
		constexpr int32 HalfTile = 16 * Pixel;
		FObject& O = C.Object(Index);
		const int32 TileX = TileOf(O.HomeX);
		const int32 TileY = TileOf(O.HomeY);
		if (O.State == ObjectState::FallsAsleep)
		{
			PutToSleep(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			if (C.EventParameter(TileX, TileY, 0x11, 1) == 0)
			{
				DeleteObject(C, Index);
				return;
			}
			O.Own[2] = C.EventParameter(TileX, TileY, 8, 8);
			if (const int32 Set = SetOfWarp(O.Own[2]); Set != 0)
			{
				O.Animation = C.AnimationOf(Set, 0);
			}
			O.AnimationStep = 0;
			C.ShowStep(O);
			O.Y -= HalfTile;
			StandOnGround(C, Index);
			O.State = EnemyState::Waits;
			O.X -= HalfTile;
			return;
		}
		if (++O.Counter > 7)
		{
			O.Counter = 0;
			C.Animate(O);
			C.ShowStep(O);
		}
		C.ShowFrame(O.X, O.Y, 3, 0, EDrawMode::Plain, 0, O.Frame, static_cast<uint32>(Index));
		for (FPlayer& P : C.S.Players)
		{
			const int32 X = (P.X - O.X) / Pixel;
			const int32 Y = (P.Y - O.Y) / Pixel;
			if (P.bPlays && int64{X} * X + int64{Y} * Y < Reach && P.Warping < 1)
			{
				EnterWarp(C, P, TileX, TileY, true);
			}
		}
	}
}
