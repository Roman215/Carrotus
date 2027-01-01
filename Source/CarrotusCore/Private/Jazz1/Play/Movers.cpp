#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/AnimationBytes.h"
#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Shots.h"

namespace Carrotus::Jazz1
{
	/** Gives way under whoever stands on it or comes near. */
	void Sink(FObjectAct& Act)
	{
		constexpr uint8 Fastest = 6;
		FObject& Object = Act.Object;
		const FPlayer& Player = Act.Player();
		const bool bCarries = Object.Kind == ObjectKind::Platform && Player.bOnPlatform && Player.PlatformObject == Act.Index;
		// It waits for who drops through it, or it would go down with them and never let them out.
		const bool bNear = Player.Column - 4 < Object.X && Object.X < Player.Column + 8 && Player.DropTime == 0;
		if (!bCarries && !bNear)
		{
			Object.B = 0;
			return;
		}
		if (Object.B < Object.A)
		{
			++Object.B;
			return;
		}
		if (Object.B == Object.A)
		{
			Act.PlayOwnSound();
		}
		if (Act.C.S.bOddStep && ++Object.C > Fastest)
		{
			Object.C = Fastest;
		}
		Act.MoveY(Object.C);
	}

	/** Falls through the picture again and again, and lets drops go from its top. */
	void Rain(FObjectAct& Act)
	{
		constexpr uint16 Breadth = 0x40;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Act.IsDue())
		{
			const int32 Aside = C.Random(Breadth);
			Fire(C, false, Object.ShotKind, 0, C.ViewTop() + 4, Object.X - 8 + Aside);
		}
		Act.MoveY(4);
		if (C.ViewBottom() < Object.Y)
		{
			Object.X = static_cast<int16>(C.Random(Breadth) + Object.HomeX);
			Object.Y = Object.HomeY;
		}
	}

	/** On the water while it is in sight, else where it belongs. */
	void Float(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		const FPlayState& S = Act.C.S;
		Object.Direction = Act.DirectionToPlayer();
		if (Act.C.ViewTop() >= S.WaterY || S.WaterY >= Act.C.ViewBottom())
		{
			Object.Y = static_cast<int16>(Object.HomeY + 0x20 - Act.Height);
			return;
		}
		const int16 Before = Object.Y;
		const int32 Goal = S.WaterY - Act.Height;
		Act.MoveY(Before < Goal ? 1 : Goal < Before ? -1 : 0);
		if (!Act.C.IsFree(Object.Y + Act.Height, Object.X))
		{
			Object.Y = Before;
		}
	}

	/** A shell that slides until something stops it. */
	void SlideAlong(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		const bool bLeft = Object.Direction < 0;
		// The original takes the sprite it shows for the frame of its animation, and so keeps an odd distance to the left.
		const int32 Odd = Act.C.IsBrought(Object.AnimationLeft) ? 0 : LoosePicture(Act.C, Object.AnimationLeft, Act.Sprite).Column;
		const int32 Front = bLeft ? Object.X - Odd - 1 : Act.Width() + Object.X + 1;
		if (Act.C.IsFree(Object.Y, Front))
		{
			Act.MoveX(bLeft ? -1 : 1);
		}
		else
		{
			Act.Vanish();
		}
		if (Act.C.IsFree(Object.Y + Act.Height + 4, Object.X))
		{
			Act.MoveY(4);
			Act.Show(Act.Mode, Act.Shift, Object.Frame, WithoutMark(Act.C, bLeft ? Object.ShootingLeft : Object.ShootingRight));
		}
	}

	/** A great stone that bounces along and shakes everything. */
	void Roll(FObjectAct& Act)
	{
		constexpr uint8 FirstLeap = 0xf8;
		constexpr int8 Fastest = 8;
		constexpr uint16 ShakeRange = 0x11;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Object.F == 0)
		{
			Object.F = 1;
			Object.E = FirstLeap;
			Object.A = FirstLeap;
		}
		if (C.S.bOddStep && static_cast<int8>(Object.A) < Fastest)
		{
			++Object.A;
		}
		Act.MoveY(static_cast<int8>(Object.A));
		if (!C.IsFree(Object.Y, Object.X + 4))
		{
			// Each leap is a little lower than the last.
			++Object.E;
			Object.A = Object.E;
			Object.D = 2;
		}
		const bool bLeft = Object.Direction < 0;
		const int32 Way = C.S.bOddStep ? 2 : 1;
		Act.MoveX(bLeft ? -Way : Way);
		if (!C.IsFree(Object.Y - 0x14, Object.X + (bLeft ? 0 : 6)))
		{
			Object.C = 2;
			Act.Vanish();
			AddEffect(C, 0, Object.DeathLeft, Object.Y, Object.X);
		}
		if (Object.C != 0)
		{
			--Object.C;
			Act.ShakeAside(ShakeRange);
		}
		if (Object.D != 0)
		{
			--Object.D;
			Act.ShakeUpAndDown(ShakeRange);
		}
	}

	/** Swallows the player who falls into it, and shoots them up after a while. */
	void LoadCannon(FObjectAct& Act)
	{
		constexpr uint8 Emptied = 0xff;
		constexpr uint8 RestAfterShot = 200;
		FObject& Object = Act.Object;
		FPlayer& Player = Act.Player();
		Object.Direction = Act.DirectionToPlayer();
		if (Object.B == Emptied)
		{
			if (--Object.F == 0)
			{
				Object.B = 0;
			}
			return;
		}
		if (Object.B == 0)
		{
			const bool bOver = static_cast<uint16>(Player.Column + 3) >> 2 == static_cast<uint16>(Act.MiddleColumn()) >> 2;
			if (!bOver || Player.Y <= Object.Y - 0x40 || Object.Y <= Player.Y)
			{
				return;
			}
			Player.Column = static_cast<int16>(Player.Column + (Object.X < Player.Column ? -1 : Player.Column < Object.X ? 1 : 0));
			Player.SpeedX = 0;
			if (Object.Y < Object.C + Player.Y)
			{
				Object.B = Object.A;
				Player.Y = Object.Y;
			}
			else
			{
				Player.Y = static_cast<int16>(Player.Y + 3);
				Player.SpeedY = 2;
			}
			return;
		}
		Player.Y = Object.Y;
		Player.Column = Object.X;
		Player.SpeedX = 0;
		Player.SpeedY = 0;
		if (--Object.B == 0)
		{
			Object.B = Emptied;
			Object.F = RestAfterShot;
			Player.Y = static_cast<int16>(Object.Y - 6);
			Player.JumpLeft = -0x0f;
			Player.bJumping = false;
			Player.bThrown = false;
			Player.IdleTime = 0;
			Act.C.PlaySound(Object.Sound);
		}
	}
}
