#include "Jazz2/Play/Enemies.h"

namespace Carrotus::Jazz2
{
	/** It comes for Spaz when he has waited too long, flies off with him and breaks down. */
	void StepSaucer(FStepContext& C, int32 Index)
	{
		constexpr int32 FliesFor = 0x50;
		constexpr int32 BeamFrom = 0x40;
		constexpr int32 LastStep = 2;
		constexpr int32 Lowest = 240 * Pixel;
		constexpr int32 Hull = 3;
		constexpr int32 HullSound = 0x93;
		constexpr int32 BeamSound = 0x12;
		constexpr int32 BeamPicture = 0x15;
		constexpr int32 Blast = 5;
		constexpr int32 Smoke = 0x48;
		constexpr int32 GrowsBy = 2;
		constexpr int32 OwnSize = 0x20;
		FObject& O = C.Object(Index);
		int32& MeetsGround = O.Own[2];
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Flies;
			O.Animation = C.AnimationOf(AnimationSet::SpazTwo, Hull);
			O.Light = 1;
			O.LightType = 2;
			O.X += C.World.ScreenWidth * (Pixel / 2);
			O.Y -= C.World.ScreenHeight * 24000;
			O.SpeedY = C.World.ScreenHeight * 24000 / 16;
			O.SpeedX = C.World.ScreenWidth * -(Pixel / 2) / FliesFor;
			MeetsGround = 1;
		}
		else if (O.State == ObjectState::Defeated || O.State == ObjectState::FallsAsleep)
		{
			DeleteObject(C, Index);
		}
		++O.Counter;
		if (O.Counter < FliesFor)
		{
			O.X += O.SpeedX;
			if ((O.Counter & 7) == 0)
			{
				C.PlaySoundAt(O, HullSound, 100);
			}
			if (O.Counter == BeamFrom)
			{
				C.PlaySoundAt(O.HomeX, O.HomeY, BeamSound, 0, 22050);
			}
			if (O.Counter >= BeamFrom)
			{
				C.ShowFrame(O.HomeX, O.HomeY - (O.Counter - BeamFrom) * O.SpeedY, 3, 1, EDrawMode::Plain, 0,
					C.FrameAt(C.AnimationOf(AnimationSet::Ammo, BeamPicture), 0), PartKey(Index, 1));
			}
		}
		else
		{
			if (O.Counter == FliesFor)
			{
				O.SpeedY = 0;
				O.SpeedX /= 4;
				AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Ammo, Blast));
				C.PlaySoundAt(O, 0x60, 0x80);
			}
			else if ((O.Counter & 3) == 0)
			{
				AddEffect(C, O.X, O.Y, C.AnimationOf(AnimationSet::Ammo, Smoke));
				if ((C.Random() & 3) == 1)
				{
					C.PlaySoundAt(O, HullSound, static_cast<int32>(C.Random() & 0x3f) + 0x28);
				}
			}
			O.Y += O.SpeedY;
			O.SpeedY += C.S.Gravity;
			O.X += O.SpeedX;
			O.SpeedX -= 0x400;
			if (MeetsGround != 0 && C.TestPoint(O.X, O.Y) != 0)
			{
				MeetsGround = 0;
				O.SpeedY = 0;
				C.PlaySoundAt(O, 0x87, 0x80);
			}
			if (O.HomeY + Lowest < O.Y)
			{
				DeleteObject(C, Index);
				return;
			}
		}
		if ((O.Counter & 3) == 3 && ++O.AnimationStep > LastStep)
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		if (const int32 Size = O.Counter * GrowsBy; Size < OwnSize)
		{
			C.ShowScaled(O.X, O.Y, 3, Size, O.Frame, static_cast<uint32>(Index));
		}
		else
		{
			C.ShowFrame(O.X, O.Y, 3, 1, EDrawMode::Plain, 0, O.Frame, static_cast<uint32>(Index));
		}
	}
}
