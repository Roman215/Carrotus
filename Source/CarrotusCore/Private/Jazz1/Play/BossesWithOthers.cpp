#include "Jazz1/Play/BossParts.h"

#include "Jazz1/Play/Waking.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 WhirlingLeft = 0x2a;
		constexpr uint8 WhirlingRight = 0x2b;
		constexpr uint8 FollowerCount = 5;

		void AdvanceFrame(FObjectAct& Act)
		{
			if (Act.C.S.Step % 5 == 0)
			{
				++Act.Object.Frame;
			}
		}

		uint8 Walk(FObjectAct& Act, int8 Direction)
		{
			Act.Object.Direction = Direction;
			Act.MoveX(Direction);
			return ShownAnimation(Act.Object);
		}

		/** Where it takes its next follower: to the player, but never close to its home. */
		int16 GoalAt(const FObject& Object, int16 Column)
		{
			if (Object.HomeX - 0x10 < Column && Column < Object.HomeX)
			{
				return static_cast<int16>(Object.HomeX - 0x10);
			}
			return Object.HomeX <= Column && Column < Object.HomeX + 0x20 ? static_cast<int16>(Object.HomeX + 0x20) : Column;
		}

		uint8 CarryFollower(FObjectAct& Act)
		{
			FPlayContext& C = Act.C;
			FObject& Object = Act.Object;
			FBoss& Boss = C.S.Boss;
			if (Object.E == 0)
			{
				Object.E = 1;
				Boss.LeaderGoal = GoalAt(Object, Act.Player().Column);
				Object.X = Object.HomeX;
				Object.Y = static_cast<int16>(Object.HomeY + 0x20 - C.Animation(1).Height);
				Object.Direction = -1;
			}
			uint8 Shown = 0;
			uint8 Carried = 0;
			if (Object.X != Boss.LeaderGoal)
			{
				Shown = Walk(Act, Boss.LeaderGoal < Object.X ? -1 : 1);
				Carried = Object.Direction < 0 ? Object.ShootingLeft : Object.ShootingRight;
			}
			if (Carried != 0 && Object.A < FollowerCount)
			{
				const FAnimation& Looks = C.Animation(Shown);
				C.ShowAnimation(Object.Mode, 0, Object.D, Looks.MuzzleRow + Object.Y, Looks.MuzzleColumn + Object.X, Carried);
			}
			if (Object.X == Boss.LeaderGoal)
			{
				Object.F = 2;
				Object.E = 0;
			}
			AdvanceFrame(Act);
			return Shown;
		}

		void LetFollowerGo(FObjectAct& Act)
		{
			constexpr int32 FollowerEvent = 4;
			FObject& Object = Act.Object;
			if (Object.A >= FollowerCount)
			{
				Object.F = 5;
				return;
			}
			--Act.C.S.Boss.Followers;
			++Object.A;
			const FAnimation& First = Act.C.Animation(0);
			SpawnObject(Act.C, static_cast<int8>(Object.Mode), Object.Y + 0x14 + First.MuzzleRow, First.MuzzleColumn + Object.X, FollowerEvent);
			Object.F = 3;
			Object.Direction = 0;
		}

		uint8 WalkHome(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			const uint8 Shown = Object.X != Object.HomeX ? Walk(Act, Object.HomeX < Object.X ? -1 : 1) : 0;
			AdvanceFrame(Act);
			if (Object.X == Object.HomeX)
			{
				Object.E = 0;
				Object.F = 4;
			}
			return Shown;
		}

		uint8 Rest(FObject& Object)
		{
			Object.Frame = 1;
			++Object.E;
			if (Object.E > 200)
			{
				Object.E = 0;
				Object.F = 1;
			}
			return Object.AnimationLeft;
		}

		/** All its followers are with it: to and fro, no longer shielded. */
		uint8 WalkAbout(FObjectAct& Act)
		{
			constexpr int32 LeftEnd = 0x18;
			FObject& Object = Act.Object;
			uint8 Shown = 0;
			if (Object.Direction < 0)
			{
				Shown = Walk(Act, -1);
				Object.Direction = Object.X < LeftEnd ? 1 : -1;
			}
			else if (Object.Direction == 1)
			{
				Shown = Walk(Act, 1);
				Object.Direction = Object.HomeX + 0x10 < Object.X ? -1 : 1;
			}
			AdvanceFrame(Act);
			return Shown;
		}

		void FallAsFollower(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			Object.Kind = ObjectKind::Enemy;
			if ((Act.C.S.Step & 3) == 0)
			{
				++Object.B;
			}
			Act.MoveY(Object.B);
			Object.Frame = 0;
			if (!Act.C.IsFree(Object.Y + Act.Height, Object.X + 3))
			{
				Object.F = 1;
				Object.E = 0;
				Object.C = 4;
			}
		}

		void Hatch(FObject& Object)
		{
			constexpr uint8 LookLength = 0x3c;
			Object.Kind = ObjectKind::Hidden;
			++Object.E;
			if (Object.E < 3 * LookLength)
			{
				Object.Frame = static_cast<uint8>(Object.E / LookLength);
				return;
			}
			Object.F = 2;
			Object.E = 0;
		}

		void FlyToLeader(FObjectAct& Act)
		{
			constexpr uint8 Arrives = 0x80;
			FObject& Object = Act.Object;
			const FBoss& Leader = Act.C.S.Boss;
			Object.Kind = ObjectKind::Enemy;
			Act.MoveY(Object.Y < Leader.LeaderY ? 1 : Leader.LeaderY < Object.Y ? -1 : 0);
			Object.Direction = static_cast<int8>(Object.X < Leader.LeaderX ? 1 : Leader.LeaderX < Object.X ? -1 : 0);
			if (Object.Y < Leader.LeaderY + 0x40)
			{
				Act.MoveX(Object.Direction);
			}
			Act.Show(Act.Mode, 0, Act.C.S.Step >> 2, Object.Direction < 0 ? WhirlingLeft : WhirlingRight);
			++Object.E;
			if (Object.E > Arrives)
			{
				Object.E = 0;
				Object.F = 4;
			}
		}

		void CircleLeader(FObjectAct& Act)
		{
			constexpr int32 AngleBetween = 0xcd;
			FObject& Object = Act.Object;
			const FBoss& Leader = Act.C.S.Boss;
			const int32 Angle = Act.C.S.Step * -8 + Act.Index % FollowerCount * AngleBetween;
			const int32 Middle = Leader.LeaderY + 0x18;
			Object.X = static_cast<int16>(Leader.LeaderX + 4 + Sine(Angle, 0x10));
			Object.Y = static_cast<int16>(Middle + Cosine(Angle, 0x2d));
			const bool bRight = Leader.LeaderDirection == 0 ? Object.Y < Middle : Leader.LeaderDirection > 0;
			Act.Show(Act.Mode, 0, Act.C.S.Step >> 2, bRight ? WhirlingRight : WhirlingLeft);
		}
	}

	/** Brings its followers one by one, and cannot be hurt before all are there. */
	void FightWithFollowers(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		FBoss& Boss = Act.C.S.Boss;
		uint8 Shown = 0;
		Object.ShotTimer = 0;
		Object.FrameTimer = 0;
		switch (Object.F)
		{
		case 0:
			Boss.Followers = FollowerCount;
			Object.F = 1;
			break;
		case 1:
			Shown = CarryFollower(Act);
			break;
		case 2:
			LetFollowerGo(Act);
			break;
		case 3:
			Shown = WalkHome(Act);
			break;
		case 4:
			Shown = Rest(Object);
			break;
		case 5:
			Shown = WalkAbout(Act);
			break;
		default:
			break;
		}
		if (Boss.Followers > 0)
		{
			Boss.Shielded = 1;
		}
		ShakeWhileLanding(Act, 0x14);
		Boss.LeaderX = Object.X;
		Boss.LeaderY = Object.Y;
		Boss.LeaderDirection = Object.Direction;
		Act.Show(Act.Mode, 0, Object.Frame, Shown);
	}

	/** Falls, hatches, flies to its leader and circles them. */
	void FollowLeader(FObjectAct& Act)
	{
		constexpr int32 ShellPieces = 6;
		FObject& Object = Act.Object;
		switch (Object.F)
		{
		case 0:
			FallAsFollower(Act);
			break;
		case 1:
			Hatch(Object);
			break;
		case 2:
			Object.Kind = ObjectKind::Hidden;
			Object.E = 1;
			ThrowPieces(Act, Object.A, ShellPieces, Object.X, Object.Y);
			Object.F = 3;
			break;
		case 3:
			FlyToLeader(Act);
			break;
		case 4:
			CircleLeader(Act);
			break;
		default:
			break;
		}
		ShakeWhileLanding(Act, 10);
	}

	/** Shoots with one weapon and the other by turns while it walks from wall to wall. */
	void FightWithTwoWeapons(FObjectAct& Act)
	{
		constexpr uint8 First = 4;
		constexpr uint8 Second = 9;
		FObject& Object = Act.Object;
		if (Object.ShotTimer == 0)
		{
			const FEvent& Event = Act.Event();
			const bool bSecond = Object.ShotKind == First;
			Object.ShotKind = bSecond ? Second : First;
			Object.ShootingLeft = bSecond ? Event.ShootingLeft : Event.C;
			Object.ShootingRight = bSecond ? Event.ShootingRight : Event.D;
		}
		if (!Act.IsDue())
		{
			return;
		}
		const bool bLeft = Object.Direction == -1;
		const bool bFree = Act.C.IsFree(Object.Y + 2 + (Act.Height >> 1), bLeft ? Object.X - 1 : Act.Width() + Object.X);
		if (bFree && !(bLeft && Object.X < 2))
		{
			Act.MoveX(bLeft ? -1 : 1);
		}
		else
		{
			Object.Direction = bLeft ? 1 : -1;
		}
	}
}
