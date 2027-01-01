#include "Jazz1/Play/ObjectAct.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 FirstColumn = 2;
		constexpr int32 LastColumn = 0xfa5;
		constexpr int32 CloseBy = 10;

		bool IsAtEnd(const FObjectAct& Act, bool bRight)
		{
			return bRight ? Act.Object.X > LastColumn : Act.Object.X < FirstColumn;
		}

		/** The column just before it: beside its left edge, or past its right one. */
		int32 FrontColumn(const FObjectAct& Act, bool bRight)
		{
			return bRight ? Act.Width() + Act.Object.X : Act.Object.X - 1;
		}

		void FallFaster(FObjectAct& Act)
		{
			constexpr uint8 Fastest = 3;
			FObject& Object = Act.Object;
			Object.A = static_cast<uint8>(Object.A + (Act.C.S.bOddStep ? 1 : 0));
			if (Object.A > Fastest)
			{
				Object.A = Fastest;
			}
			Act.MoveY(Object.A);
			if (Act.IsOnGround())
			{
				Object.A = 0;
			}
		}

		void DriftToPlayer(FObjectAct& Act)
		{
			constexpr int32 Near = 0x20;
			const int32 Off = Act.Player().Y - Act.Object.Y;
			Act.MoveY(Off > Near ? 1 : Off < -Near ? -1 : 0);
		}
	}

	/** To and fro, turning at walls and before the ground ends. */
	void Patrol(FObjectAct& Act)
	{
		if (!Act.IsDue())
		{
			return;
		}
		const bool bRight = Act.Object.Direction != -1;
		const int32 Front = FrontColumn(Act, bRight);
		const int32 Y = Act.Object.Y + 2;
		if (!Act.C.IsFree(Y + (Act.Height >> 1), Front) || Act.C.IsFree(Y + Act.Height, Front) || IsAtEnd(Act, bRight))
		{
			Act.Object.Direction = bRight ? -1 : 1;
			return;
		}
		Act.MoveX(bRight ? 1 : -1);
	}

	/** Comes after the player as far as the ground reaches; the shy ones only while they look the other way. */
	void FollowPlayer(FObjectAct& Act, bool bOnlyUnseen)
	{
		if (!Act.IsDue())
		{
			return;
		}
		const FPlayer& Player = Act.Player();
		const FObject& Object = Act.Object;
		const bool bLeft = Player.Column + CloseBy < Object.X;
		const bool bRight = Object.X + CloseBy < Player.Column;
		if ((!bLeft && !bRight) || (bOnlyUnseen && Player.bFacesRight != bRight))
		{
			return;
		}
		const int32 Front = FrontColumn(Act, bRight);
		if (Act.C.IsFree((Act.Height >> 1) + Object.Y, Front) && !Act.C.IsFree(Object.Y + 2 + Act.Height, Front) && !IsAtEnd(Act, bRight))
		{
			Act.MoveX(bRight ? 1 : -1);
			Act.Object.Direction = bRight ? 1 : -1;
		}
	}

	/** Walks off edges and falls, turning at walls; some turn after a player they have passed. */
	void WalkAndFall(FObjectAct& Act, bool bComesBack)
	{
		constexpr int32 FarBehind = 0x1e;
		FObject& Object = Act.Object;
		if (Object.A != 0)
		{
			if (Object.A == 1)
			{
				Act.MoveX(Object.Direction);
			}
			FallFaster(Act);
		}
		if (!Act.IsDue())
		{
			return;
		}
		if (!Act.IsOnGround())
		{
			Object.A = Object.A == 0 ? uint8{1} : Object.A;
			return;
		}
		const bool bRight = Object.Direction != -1;
		if (bComesBack && (bRight ? Act.Player().Column + FarBehind < Object.X : Object.X < Act.Player().Column - FarBehind))
		{
			Object.Direction = bRight ? -1 : 1;
		}
		Object.A = 0;
		if (!Act.C.IsFree((Act.Height >> 1) + Object.Y, Object.X + (bRight ? Act.Width() : 0)) || IsAtEnd(Act, bRight))
		{
			Object.Direction = bRight ? -1 : 1;
			return;
		}
		Act.MoveX(bRight ? 1 : -1);
	}

	/** Along one of the level's paths, round and round. */
	void FollowPath(FObjectAct& Act, uint8 PathNumber, bool bUnderWater)
	{
		constexpr uint8 FirstStep = 2;
		FObject& Object = Act.Object;
		const FPath& Path = Act.C.World.Level.Paths[PathNumber & (PathCount - 1)];
		if (!Act.IsDue() && Object.F >= FirstStep && Object.F <= Path[0])
		{
			return;
		}
		Object.MoveTimer = 0;
		Object.F = Object.F < Path[0] && Object.F >= FirstStep ? static_cast<uint8>(Object.F + 1) : FirstStep;
		const int16 Before = Object.X;
		Object.X = static_cast<int16>(Object.HomeX + static_cast<int8>(Path[Object.F] >> 8));
		Object.Y = static_cast<int16>(Object.HomeY + static_cast<int8>(Path[Object.F] & 0xff));
		if (bUnderWater && Object.Y < Act.C.S.WaterY)
		{
			Object.Y = Act.C.S.WaterY;
		}
		if (Object.X != Before)
		{
			Object.Direction = Before < Object.X ? 1 : -1;
		}
	}

	void FlyAcross(FObjectAct& Act)
	{
		constexpr int32 LastEdge = 0x7af;
		if (!Act.IsDue())
		{
			return;
		}
		FObject& Object = Act.Object;
		const bool bRight = Object.Direction != -1;
		const int32 Edge = Act.Width() + Object.X;
		if (!Act.C.IsFree((Act.Height >> 1) + Object.Y, bRight ? Edge + 1 : Object.X - 1))
		{
			Object.Direction = bRight ? -1 : 1;
		}
		else if (bRight ? Edge < LastEdge : Object.X > 1)
		{
			Act.MoveX(bRight ? 1 : -1);
		}
	}

	void FlyUpAndDown(FObjectAct& Act)
	{
		constexpr int32 Bottom = 0x7fe;
		if (!Act.IsDue())
		{
			return;
		}
		FObject& Object = Act.Object;
		const bool bDown = Object.Direction != -1;
		const int32 Foot = Object.Y + Act.Height;
		if (!Act.C.IsFree(bDown ? Foot + 1 : Object.Y - 1, Object.X + 4) || (bDown ? Foot > Bottom : Object.Y < 2))
		{
			Object.Direction = bDown ? -1 : 1;
			return;
		}
		Act.MoveY(bDown ? 1 : -1);
	}

	/** As far to each side of its home as its event says. */
	void SwingAcross(FObjectAct& Act)
	{
		if (!Act.IsDue())
		{
			return;
		}
		FObject& Object = Act.Object;
		const uint8 Reach = Act.Event().A;
		const bool bRight = Object.Direction != -1;
		Act.MoveX(bRight ? 1 : -1);
		++Object.F;
		if (Object.F > Object.A)
		{
			Object.X = static_cast<int16>(Object.HomeX + (bRight ? Reach : -Reach));
			Object.A = static_cast<uint8>(Reach << 1);
			Object.F = 0;
			Object.Direction = bRight ? -1 : 1;
		}
	}

	void KeepLevelWithPlayer(FObjectAct& Act)
	{
		constexpr int32 Bottom = 0x7ff;
		FObject& Object = Act.Object;
		const FPlayer& Player = Act.Player();
		if (Act.IsDue())
		{
			const int32 Foot = Object.Y + Act.Height;
			if (Player.Y < Object.Y)
			{
				Act.MoveY(Act.C.IsFree(Object.Y - 1, Object.X + 3) && Object.Y > 1 ? -1 : 0);
			}
			else if (Object.Y < Player.Y && Act.C.IsFree(Foot + 1, Object.X + 3) && Foot < Bottom)
			{
				Act.MoveY(1);
			}
		}
		Object.Direction = Player.Column < Object.X ? -1 : 1;
	}

	/** Through the air after a player who looks away. */
	void Prowl(FObjectAct& Act)
	{
		if (!Act.IsDue())
		{
			return;
		}
		const FPlayer& Player = Act.Player();
		FObject& Object = Act.Object;
		const bool bRight = Object.X < Player.Column - CloseBy - 1 && Player.bFacesRight;
		const bool bLeft = Player.Column + CloseBy < Object.X && !Player.bFacesRight;
		if (bRight || bLeft)
		{
			Act.MoveX(bRight ? 1 : -1);
			Object.Direction = bRight ? 1 : -1;
			DriftToPlayer(Act);
		}
	}

	/** Up and down on the spot; its direction is its speed meanwhile. */
	void Hop(FObjectAct& Act)
	{
		constexpr int8 Fastest = 5;
		FObject& Object = Act.Object;
		if (Act.IsDue() && Object.E == 1)
		{
			Act.PlayOwnSound();
			Object.E = 0;
			Object.Direction = static_cast<int8>(-Object.A);
			Object.D = 0;
		}
		++Object.D;
		if ((Object.D & 3) == 0)
		{
			++Object.Direction;
		}
		if (Object.Direction > Fastest)
		{
			Object.Direction = Fastest;
		}
		Act.MoveY(Object.Direction);
		if (Object.Y < 0 || Object.Y < static_cast<uint16>(Object.HomeY))
		{
			return;
		}
		Object.Y = Object.HomeY;
		if (Object.B == 0)
		{
			Object.B = Act.Event().B;
			Object.E = 1;
		}
		else
		{
			--Object.B;
		}
	}

	/** A bubble on its way up, around what is above it; its home follows it in pixels. */
	void Rise(FObjectAct& Act)
	{
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Object.A == 0)
		{
			Object.HomeX = static_cast<int16>(Object.X << 2);
			Object.A = 1;
		}
		const auto IsFreeAt = [&](int32 Aside) { return C.IsFree(Object.Y - 1, static_cast<uint16>(Object.HomeX + Aside) >> 2); };
		if (Object.Y < 1 || !IsFreeAt(0))
		{
			const int32 Aside = IsFreeAt(-1) ? -1 : IsFreeAt(1) ? 1 : 0;
			if (Aside == 0)
			{
				Act.Vanish();
			}
			else
			{
				Object.Direction = static_cast<int8>(Aside);
				Object.HomeX = static_cast<int16>(Object.HomeX + Aside);
				Act.MoveY(-1);
			}
		}
		else
		{
			Act.MoveY(-1);
		}
		const uint16 X = static_cast<uint16>(Object.HomeX + Sine(C.S.Step * 0x10 + Act.Index * 0x80 + Object.Y, 8));
		Object.X = static_cast<int16>(X >> 2);
		Act.Shift = X & 3;
		if (Object.Y < C.S.WaterY)
		{
			Act.Vanish();
		}
	}

	/** Turns to the player while it stands, falls while it does not. */
	void FallToGround(FObjectAct& Act)
	{
		if (Act.IsOnGround())
		{
			Act.Object.A = 0;
			Act.Object.Direction = Act.DirectionToPlayer();
			return;
		}
		Act.Object.A = 1;
		FallFaster(Act);
	}
}
