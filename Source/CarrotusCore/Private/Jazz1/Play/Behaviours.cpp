#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/Shots.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		void Drop(FObjectAct& Act)
		{
			if (!Act.IsDue())
			{
				return;
			}
			Act.MoveY(1);
			// Some come in again at the top of the picture.
			if (Act.Object.A != 0 && Act.C.ViewBottom() < Act.Object.Y)
			{
				Act.Object.Y = static_cast<int16>(Act.C.ViewTop());
			}
		}

		void TakeAim(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			++Object.ShotTimer;
			if (Object.ShotWait < Object.ShotTimer)
			{
				Object.ShotTimer = 0;
			}
			const FAnimation& Looks = Act.C.Animation(ShownAnimation(Object));
			Object.Direction = AimAtPlayer(Act.C, Object.ShotTimer == 0, Object.ShotKind, Object.Direction, Looks.MuzzleRow + Object.Y,
				Looks.MuzzleColumn + Object.X);
			if (Act.IsDue())
			{
				Act.MoveX(Object.Direction);
			}
		}

		void PassBy(FObjectAct& Act)
		{
			constexpr int32 ColumnsAhead = 0x9f;
			constexpr int32 ColumnsBehind = 0x50;
			if (!Act.IsDue())
			{
				return;
			}
			Act.MoveX(Act.Object.Direction);
			const int32 X = Act.Object.X;
			const auto IsClose = [&](int32 View, int32, int32) { return X <= View + Act.C.ExtraColumns() + ColumnsAhead && X + ColumnsBehind >= View; };
			if (!Act.C.IsInAnyView(IsClose))
			{
				Act.Vanish();
				Act.C.S.Awake[GridIndex(Act.Object.TileX, Act.Object.TileY)] = 0;
			}
		}

		/** Runs from under the player's shots; whoever lets it live long finds it slower. */
		void Scurry(FObjectAct& Act)
		{
			FPlayContext& C = Act.C;
			FObject& Object = Act.Object;
			if (Object.F != 0 || !Act.IsDue())
			{
				return;
			}
			if (C.IsFree(Object.Y + Act.Height, Object.X + 1))
			{
				Act.MoveY(2);
			}
			if ((C.S.Ticks & 0x7f) == 0)
			{
				++Object.MoveWait;
			}
			if (Object.Direction != 1 && Object.Direction != -1)
			{
				return;
			}
			if (C.IsFree(Object.Y + 6, Object.X + (Object.Direction > 0 ? 2 : 0)))
			{
				Act.MoveX(Object.Direction);
				return;
			}
			Act.MoveY(-4);
			Object.Direction = static_cast<int8>(-Object.Direction);
		}

		void HangSpring(FObject& Object)
		{
			Object.AnimationLeft = Object.B == 1 ? Object.A : Object.AnimationRight;
		}

		void ShowMirror(FObjectAct& Act, EPicture Kind)
		{
			FPlayContext& C = Act.C;
			C.ShowSprite(Act.Mode, 0, C.World.Level.MoonSprite + (C.S.Camera.X & 3), Act.Object.Y - 2, Act.Object.X);
			C.Out.Pictures[static_cast<std::size_t>(C.Out.PictureCount - 1)].Kind = Kind;
			Act.bShown = true;
		}

		bool IsUnderWater(const FObjectAct& Act)
		{
			return Act.C.S.WaterY < Act.Object.Y + Act.Height - 3;
		}

		uint8 LooksWhenDry(const FObject& Object)
		{
			return Object.Direction < 0 ? Object.A : Object.B;
		}

		/** Out of the water it only shows itself, with a look of its own. */
		void LieDry(FObjectAct& Act)
		{
			Act.Show(Act.Mode, Act.Shift, Act.Object.Frame, LooksWhenDry(Act.Object));
		}

		void SwimPath(FObjectAct& Act)
		{
			if (IsUnderWater(Act))
			{
				FollowPath(Act, Act.Object.C, true);
				return;
			}
			if (Act.IsOnGround())
			{
				Act.MoveY(1);
			}
			LieDry(Act);
		}

		void TurnSlowly(FObjectAct& Act)
		{
			if (Act.Object.B < Act.Object.A)
			{
				++Act.Object.B;
				return;
			}
			Act.Object.B = 0;
			Act.Object.Direction = Act.DirectionToPlayer();
		}

		bool HidesAboveWater(const FObjectAct& Act)
		{
			return Act.Object.Y + Act.Height < Act.C.S.WaterY;
		}

		/** Shoots for a while, then rests, and stays unseen while the water is below it. */
		void ShootUnderWater(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			const FEvent& Event = Act.Event();
			if (HidesAboveWater(Act))
			{
				Object.ShotTimer = 0;
				Act.bShown = true;
				return;
			}
			Object.Direction = Act.DirectionToPlayer();
			++Object.F;
			const bool bShoots = Event.ShotWait < Object.F;
			Object.ShotTimer = static_cast<uint8>(bShoots && Act.C.S.bOddStep ? Object.ShotWait + 2 : 0);
			if (bShoots && Event.ShotWait + Object.A < Object.F)
			{
				Object.F = 0;
			}
		}
	}

	std::optional<uint8> LooksAtRest(const FObjectAct& Act)
	{
		const FObject& Object = Act.Object;
		const bool bSwims = Object.Behaviour == ObjectBehaviour::PatrolsUnderWater || Object.Behaviour == ObjectBehaviour::OnPathUnderWater;
		if (Object.Behaviour == ObjectBehaviour::ShootsUnderWater && HidesAboveWater(Act))
		{
			return std::nullopt;
		}
		return bSwims && !IsUnderWater(Act) ? LooksWhenDry(Object) : ShownAnimation(Object);
	}

	void Behave(FObjectAct& Act)
	{
		namespace B = ObjectBehaviour;
		switch (Act.Object.Behaviour)
		{
		case B::FacesPlayer:
			Act.Object.Direction = Act.DirectionToPlayer();
			break;
		case B::Drops:
			Drop(Act);
			break;
		case B::Patrols:
			Patrol(Act);
			break;
		case B::Follows:
			FollowPlayer(Act, false);
			break;
		case B::WalksAndFalls:
			WalkAndFall(Act, false);
			break;
		case B::OnPath:
			FollowPath(Act, Act.Object.A, false);
			break;
		case B::Segmented:
			CrawlInSegments(Act);
			break;
		case B::TakesAim:
			TakeAim(Act);
			break;
		case B::Falls:
			FallToGround(Act);
			break;
		case B::FliesAcross:
			FlyAcross(Act);
			break;
		case B::FliesUpAndDown:
			FlyUpAndDown(Act);
			break;
		case B::SwingsAcross:
			SwingAcross(Act);
			break;
		case B::KeepsLevel:
			KeepLevelWithPlayer(Act);
			break;
		case B::PassesBy:
			PassBy(Act);
			break;
		case B::Waits:
			Act.IsDue();
			break;
		case B::BreakingBlock:
		case B::Scenery:
			Act.bShown = true;
			break;
		case B::Rains:
			Rain(Act);
			break;
		case B::Reviving:
			Scurry(Act);
			break;
		case B::HangingSpring:
			HangSpring(Act.Object);
			break;
		case B::Floats:
			Float(Act);
			break;
		case B::Bridge:
			SwayBridge(Act);
			break;
		case B::TurnsOnChain:
			TurnOnChain(Act);
			break;
		case B::SwingsOnChain:
			SwingOnChain(Act);
			break;
		case B::Circles:
			Circle(Act);
			break;
		case B::SwingsOnArc:
			SwingOnArc(Act);
			break;
		case B::Prowls:
			Prowl(Act);
			break;
		case B::Hops:
			Hop(Act);
			break;
		case B::FollowsUnseen:
			FollowPlayer(Act, true);
			break;
		case B::WalksAndComesBack:
			WalkAndFall(Act, true);
			break;
		case B::Sinks:
			Sink(Act);
			break;
		case B::InShell:
			FightInShell(Act);
			break;
		case B::Mirror:
			ShowMirror(Act, EPicture::Mirror);
			break;
		case B::OtherMirror:
			ShowMirror(Act, EPicture::OtherMirror);
			break;
		case B::FromAir:
			FightFromAir(Act);
			break;
		case B::Storms:
			FightByStorming(Act);
			break;
		case B::Slides:
			SlideAlong(Act);
			break;
		case B::HasFollowers:
			FightWithFollowers(Act);
			break;
		case B::HasTwoWeapons:
			FightWithTwoWeapons(Act);
			break;
		case B::Rolls:
			Roll(Act);
			break;
		case B::FollowsLeader:
			FollowLeader(Act);
			break;
		case B::Leaps:
			FightByLeaping(Act);
			break;
		case B::PatrolsUnderWater:
			if (IsUnderWater(Act))
			{
				Patrol(Act);
			}
			else
			{
				LieDry(Act);
			}
			break;
		case B::OnPathUnderWater:
			SwimPath(Act);
			break;
		case B::TurnsSlowly:
			TurnSlowly(Act);
			break;
		case B::Cannon:
			LoadCannon(Act);
			break;
		case B::ShootsUnderWater:
			ShootUnderWater(Act);
			break;
		case B::Rises:
			Rise(Act);
			break;
		case B::BreathesFire:
			FightWithFire(Act);
			break;
		case B::Hunts:
			HuntPlayer(Act);
			break;
		case B::InWhirl:
			FightInWhirl(Act);
			break;
		case B::CirclesBoss:
			CircleBoss(Act);
			break;
		default:
			break;
		}
	}
}
