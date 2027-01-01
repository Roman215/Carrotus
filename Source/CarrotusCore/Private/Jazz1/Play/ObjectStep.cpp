#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/LevelEnd.h"
#include "Jazz1/Play/Shots.h"
#include "Jazz1/Play/Touch.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 NeverAgain = 2;

		/** Takes up the picture the object shows now. */
		void FindLooks(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			const FAnimation& Animation = Act.C.Animation(ShownAnimation(Object));
			if (Animation.FrameCount != 0)
			{
				Object.Frame = static_cast<uint8>(Object.Frame % Animation.FrameCount);
				Act.Sprite = Animation.Sprites[Object.Frame];
			}
			Act.Height = Animation.Height;
		}

		/** Its bar is empty: it sinks among blasts until the end. */
		void StepDyingBoss(FObjectAct& Act)
		{
			FPlayContext& C = Act.C;
			FObject& Object = Act.Object;
			FindLooks(Act);
			C.S.Player.IdleTime = 0;
			if (C.S.bOddStep && --C.S.Boss.Fall == 0)
			{
				// Two pieces make room for the body.
				C.S.Pieces[0].Animation = 0;
				C.S.Pieces[1].Animation = 0;
				AddPiece(C, EPiece::Still, ShownAnimation(Object), 0, -10, Object.Y, Object.X);
				EndBoss(Act, Object.X * 4 - 0x94, Object.Y - 0x64);
			}
			if (C.IsFree(Object.Y + Act.Height, Act.MiddleColumn()))
			{
				Act.MoveY(C.S.bOddStep ? 1 : 0);
			}
			if (C.S.End.Phase != EEndPhase::None || (C.S.Step >> 2 & 1) == 0)
			{
				return;
			}
			Act.Show(0, 0, Object.Frame, ShownAnimation(Object));
			if (Act.Sprite == 0)
			{
				return;
			}
			constexpr uint8 LastBlast = 0x7a;
			const uint16 Columns = static_cast<uint16>(Act.Width());
			const uint16 Rows = static_cast<uint16>(C.SpriteHeight(Act.Sprite));
			Act.ShakeAside(8);
			Act.ShakeUpAndDown(8);
			const uint16 Kind = C.Random(3);
			const int32 Column = Object.X + C.Random(Columns);
			const int32 Y = Object.Y + C.Random(Rows);
			if (Kind == 0)
			{
				AddEffect(C, FPicture::InFront, static_cast<uint8>(C.S.Player.BlastAnimation), Y - 8, Column - 3);
			}
			else if (Kind == 1)
			{
				const int32 SpeedX = 2 - C.Random(5);
				const int32 SpeedY = 3 - C.Random(10);
				AddPiece(C, EPiece::Animation, C.World.Level.SparkAnimation, SpeedX, SpeedY, Y - 8, Column - 3);
			}
			else
			{
				AddEffect(C, FPicture::InFront, LastBlast, Y, Column);
			}
		}

		void LookForBird(const FObject& Object, FPlayer& Player)
		{
			const bool bAhead = Player.bFacesRight ? Player.BirdColumn < Object.X : Object.X < Player.BirdColumn;
			const bool bWorthIt = Object.Kind == ObjectKind::Enemy || Object.Kind == ObjectKind::Boss || Object.Kind == ObjectKind::Charge;
			if (Player.BirdY - 0x10 < Object.Y && Object.Y < Player.BirdY + 0x30 && bAhead && bWorthIt)
			{
				Player.bBirdSees = true;
			}
		}

		void FireFrom(FObjectAct& Act, uint8 Animation)
		{
			const FAnimation& Looks = Act.C.Animation(Animation);
			Fire(Act.C, false, Act.Object.ShotKind, Act.Object.Direction, Looks.MuzzleRow + Act.Object.Y, Looks.MuzzleColumn + Act.Object.X);
		}

		void AdvanceFrame(FObject& Object)
		{
			++Object.FrameTimer;
			if (Object.FrameWait < Object.FrameTimer)
			{
				++Object.Frame;
				Object.FrameTimer = 0;
			}
		}

		/** Shoots when its time has come; true while that is all it does. */
		bool Shoot(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			if (Object.ShotWait == 0 || Object.Behaviour == ObjectBehaviour::TakesAim)
			{
				return false;
			}
			++Object.ShotTimer;
			if (Object.ShotTimer < Object.ShotWait || (Act.Event().Volley != 0 && Object.Volley == 0))
			{
				return false;
			}
			--Object.Volley;
			if (Object.ShotTimer == Object.ShotWait)
			{
				Object.Frame = 0;
			}
			const uint8 Shooting = Object.Direction < 0 ? Object.ShootingLeft : Object.ShootingRight;
			if (Shooting == ShownAnimation(Object))
			{
				FireFrom(Act, Shooting);
				Object.ShotTimer = 0;
				return false;
			}
			if (Object.Behaviour == ObjectBehaviour::BreakingBlock || Object.Behaviour == ObjectBehaviour::Bridge)
			{
				return false;
			}
			AdvanceFrame(Object);
			const int32 Frames = Act.C.Animation(Shooting).FrameCount;
			if (Object.Frame >= Frames)
			{
				Object.Frame = 0;
				Object.ShotTimer = 0;
				return false;
			}
			if (Object.Frame == std::max(Frames - 2, 0))
			{
				FireFrom(Act, Shooting);
				++Object.Frame;
			}
			Act.Show(Act.Mode, 0, Object.Frame, Shooting);
			return true;
		}

		/** A spring that was jumped on shows its other animation once. */
		void SettleSpring(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			if (Object.Behaviour == ObjectBehaviour::HangingSpring && Act.C.Animation(Object.A).FrameCount <= Object.Frame)
			{
				Object.AnimationLeft = Object.AnimationRight;
				Object.Frame = 1;
				Object.B = 0;
			}
		}

		struct FReach
		{
			int32 Left;
			int32 Right;
			int32 Above;
			int32 Below;
		};

		/** How far from the view things stay awake: the fewer there are, the farther. */
		FReach ReachOf(const FObjectAct& Act)
		{
			const int16 Awake = Act.C.S.ObjectsAwake;
			if (Act.Object.Kind == ObjectKind::Platform)
			{
				return {0x78, 200, 0xc0, 0x180};
			}
			if (Awake < 6)
			{
				return {0x140, 400, 0x140, 0x200};
			}
			if (Awake < 0x0b)
			{
				return {0xa0, 0xf0, 0xc0, 0x180};
			}
			if (Awake < 0x15)
			{
				return {0x50, 0xa0, 0xa0, 0x140};
			}
			if (Awake < 0x1f)
			{
				return {0x30, 0x80, 0x80, 0x120};
			}
			return {0x20, 0x68, 0x60, 0x120};
		}

		bool IsNear(const FObjectAct& Act)
		{
			constexpr int32 LevelEnds = 0x800;
			const FObject& Object = Act.Object;
			const FReach Reach = ReachOf(Act);
			const int32 Right = Object.X + Reach.Left;
			const auto IsNearView = [&](int32 View, int32 ViewY, int32)
			{
				return Right >= View && ViewY <= Object.Y + Reach.Above && Object.X <= View + Act.C.ExtraColumns() + Reach.Right
					&& Object.Y <= ViewY + Act.C.ExtraRows() + Act.C.World.AwakeBelow + Reach.Below;
			};
			if (Right < 0 || Object.Y >= LevelEnds || Object.X >= LevelEnds)
			{
				return false;
			}
			// With as many awake as a larger view has, things would fall asleep nearer to it than they wake, and be gone when it reaches them.
			return Act.C.IsInAnyView(IsNearView) || (Act.C.SeesMore() && IsHomeAwake(Act.C, Object));
		}

		void MovePlatform(FObjectAct& Act)
		{
			for (int32 Index = 0; Index < Act.C.S.PlayerCount; ++Index)
			{
				FPlayer& Player = Act.C.S.Of(Index).Player;
				if (Act.Object.Kind == ObjectKind::Platform && Player.PlatformObject == Act.Index)
				{
					Player.PlatformMoveX = static_cast<int16>((Act.Object.X - Player.PlatformMoveX) * 4 + Act.Slide);
					Player.PlatformMoveY = static_cast<int16>(Act.Object.Y - Player.PlatformMoveY);
				}
			}
		}

		void StepLiving(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			++Object.MoveTimer;
			for (int32 Index = 0; Index < Act.C.S.PlayerCount; ++Index)
			{
				FPlayer& Player = Act.C.S.Of(Index).Player;
				LookForBird(Object, Player);
				if (Object.Kind == ObjectKind::Platform && Player.PlatformObject == Act.Index)
				{
					// Where it was; how far it went is known once it has moved.
					Player.PlatformMoveX = Object.X;
					Player.PlatformMoveY = Object.Y;
				}
			}
			if (Shoot(Act))
			{
				return;
			}
			AdvanceFrame(Object);
			SettleSpring(Act);
			FindLooks(Act);
			Behave(Act);
		}

		/** In the ice it does nothing but shake before it is out, and then goes on as if nothing had been. */
		void StepFrozen(FObjectAct& Act)
		{
			constexpr uint8 ShakesFrom = 0x1d;
			FPlayContext& C = Act.C;
			const FObject& Object = Act.Object;
			const bool bShakes = --C.S.ObjectFrozen[static_cast<std::size_t>(Act.Index)] <= ShakesFrom;
			const int32 Down = bShakes ? C.Random(2) : 0;
			const bool bInIce = !bShakes || C.Random(2) != 0;
			FindLooks(Act);
			const int32 First = C.Out.PictureCount;
			if (const std::optional<uint8> Looks = LooksAtRest(Act))
			{
				C.ShowAnimation(Object.Mode, Act.Shift, Object.Frame, Object.Y + Down, Object.X, *Looks);
			}
			for (FPicture& Picture : std::span(C.Out.Pictures).subspan(static_cast<std::size_t>(First), static_cast<std::size_t>(C.Out.PictureCount - First)))
			{
				Picture.bFrozen = bInIce;
			}
			if (!IsNear(Act))
			{
				PutToSleep(C, Act.Index);
			}
		}

		/** False if the step ends with this object. */
		bool StepObject(FObjectAct& Act)
		{
			constexpr uint8 HighView = 3;
			FPlayContext& C = Act.C;
			const FObject& Object = Act.Object;
			const bool bOfBlocks = Object.Behaviour == ObjectBehaviour::OfBlocks;
			if (bOfBlocks || Object.Kind == ObjectKind::Boss)
			{
				if (Object.Health < 1)
				{
					if (bOfBlocks)
					{
						CollapseBlocks(Act);
						return false;
					}
					StepDyingBoss(Act);
					return true;
				}
				C.S.Boss.Object = static_cast<int16>(Act.Index);
				C.S.Boss.Health = Object.Health;
			}
			if (bOfBlocks)
			{
				FightFromBlocks(Act);
			}
			else
			{
				StepLiving(Act);
			}
			if (C.World.Level.View < HighView || Object.Kind != ObjectKind::Boss)
			{
				MovePlatform(Act);
				if (!IsNear(Act))
				{
					PutToSleep(C, Act.Index);
				}
			}
			if (!Act.bShown)
			{
				C.ShowAnimation(Act.Mode, Act.Shift, Object.Frame, Object.Y, Object.X, ShownAnimation(Object));
			}
			return true;
		}
	}

	FAcross SplitPixels(int32 Pixels)
	{
		// To the left it comes out a pixel too far.
		return {static_cast<int16>((Pixels < 0 ? Pixels - 4 : Pixels) / 4), static_cast<uint8>(Pixels < 0 ? 3 - (-Pixels & 3) : Pixels & 3)};
	}

	void PutBlock(FPlayContext& C, uint8 Block, int32 TileY, int32 TileX)
	{
		C.ShowBlock(Block, TileY << 5, TileX << 3);
		C.S.Grid[GridIndex(static_cast<uint32>(TileX), static_cast<uint32>(TileY))] = Block;
	}

	void EndBoss(FObjectAct& Act, int32 CameraX, int32 CameraY)
	{
		constexpr int16 Fallen = -10;
		FPlayContext& C = Act.C;
		const FObject& Object = Act.Object;
		ReleaseObjects(C);
		C.S.Boss.Fall = Fallen;
		++C.S.Player.Kills;
		C.S.Player.Score += Object.Points;
		Act.PlayOwnSound();
		StartLevelEnd(C, CameraX, CameraY);
		Act.Vanish();
		C.S.Awake[GridIndex(Object.TileX, Object.TileY)] = NeverAgain;
	}

	void StepObjects(FPlayContext& C)
	{
		FPlayState& S = C.S;
		S.Boss.Shielded = 0;
		S.Boss.Health = 0;
		for (int32 Index = 0; Index < S.PlayerCount; ++Index)
		{
			FPlayer& Player = S.Of(Index).Player;
			Player.bBirdSees = false;
			Player.bOnBridge = false;
			Player.PlatformMoveX = 0;
			Player.PlatformMoveY = 0;
		}
		int16 Awake = 0;
		for (int32 Index = 0; Index < ObjectCount; ++Index)
		{
			const std::size_t Place = static_cast<std::size_t>(Index);
			if (S.ObjectUsed[Place] == 0)
			{
				continue;
			}
			++Awake;
			C.GiveTurnNear(S.Objects[Place].X, S.Objects[Place].Y, Index);
			FObjectAct Act{C, Index, S.Objects[Place]};
			C.ShowsNow(ShownBy::FirstObject + Index);
			if (S.ObjectFrozen[Place] != 0)
			{
				StepFrozen(Act);
				continue;
			}
			Act.Mode = static_cast<uint8>(Act.Object.Mode + S.ObjectFlash[Place]);
			if (!StepObject(Act))
			{
				break;
			}
		}
		C.GiveTurn(0);
		S.ObjectsAwake = Awake;
	}
}
