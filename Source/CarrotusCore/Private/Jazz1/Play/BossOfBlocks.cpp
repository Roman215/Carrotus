#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Waking.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** The event of what the bosses let go: hunters here, companions around the one in the whirl. */
		constexpr int32 CompanionEvent = 0x74;
		constexpr uint8 EmptyChair = 0xf0;
		constexpr uint8 Waiting = 1;
		constexpr uint8 Laughing = 2;
		constexpr uint8 Launching = 3;
		constexpr uint8 Working = 4;

		/** A part of the wall it stands in: what is shown of it while it holds, and what is left behind. */
		struct FWall
		{
			int16 X;
			uint8 Animation;
		};
		constexpr int32 WallY = 0xe0;
		constexpr int32 WallRow = 7;
		constexpr std::array<FWall, 3> Walls{{{0x80, 0x1d}, {0x95, 0x1e}, {0x82, 0x1f}}};

		/** The wall before it gives way once: its block goes, and its picture flies off. */
		void BreakWall(FPlayContext& C, const FWall& Wall, int32 SpeedX, int32 TileX, uint8 Whole, uint8 Broken)
		{
			if (C.S.Grid[GridIndex(static_cast<uint32>(TileX), WallRow)] == Whole)
			{
				AddPiece(C, EPiece::Sprite, C.Animation(Wall.Animation).Sprites[0], SpeedX, -3, WallY, Wall.X);
				PutBlock(C, Broken, WallRow, TileX);
			}
		}

		void ShowWalls(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			std::size_t Broken = 0;
			if (Object.Health <= (Object.D << 1) / 3)
			{
				const bool bLast = Object.Health <= Object.D / 3;
				Broken = bLast ? 2 : 1;
				if (bLast)
				{
					BreakWall(Act.C, Walls[1], -1, 0x12, 0xa5, 0xa2);
				}
				else
				{
					BreakWall(Act.C, Walls[0], 1, 0x10, 0xa3, 0xa0);
				}
			}
			Object.X = Walls[Broken].X;
			Object.Y = WallY;
			Object.Direction = -1;
			Object.AnimationLeft = Walls[Broken].Animation;
			Object.Frame = 0;
			Act.Show(Act.Mode, 0, Object.Frame, Object.AnimationLeft);
		}

		/** Three hunters at a time, and new ones only once all are gone. */
		void LaunchHunters(FObjectAct& Act)
		{
			constexpr int32 HuntersAtOnce = 3;
			constexpr uint16 LaunchFrame = 4;
			FPlayContext& C = Act.C;
			const uint16 Frame = static_cast<uint16>((C.S.Step & 0x3f) >> 3);
			C.ShowAnimation(0, 0, Frame, 0xb0, 0xa4, Launching);
			if (Frame != LaunchFrame)
			{
				return;
			}
			for (std::size_t Place = 0; Place < C.S.Objects.size(); ++Place)
			{
				if (C.S.ObjectUsed[Place] != 0 && C.S.Objects[Place].Behaviour == ObjectBehaviour::Hunts)
				{
					return;
				}
			}
			for (int32 Hunter = 0; Hunter < HuntersAtOnce; ++Hunter)
			{
				SpawnCompanion(Act, 0, 0xbe, 0xa8);
			}
		}

		void ShowChair(FPlayContext& C)
		{
			const FAnimation& Looks = C.Animation(Working);
			C.ShowSprite(0, 0, EmptyChair, Looks.Rows[0] + 0x8c, Looks.Columns[0] + 0x98);
		}

		void OpenWay(FPlayContext& C)
		{
			constexpr uint8 Closed = 0x9c;
			if (C.S.Grid[GridIndex(0x13, 6)] != Closed)
			{
				return;
			}
			PutBlock(C, 0x6e, 5, 0x14);
			PutBlock(C, 0x36, 5, 0x15);
			PutBlock(C, 0xaa, 6, 0x13);
			PutBlock(C, 0xab, 6, 0x14);
			PutBlock(C, 0xac, 6, 0x15);
			PutBlock(C, 0xa1, 7, 0x11);
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				FPlayer& Player = C.S.Of(Index).Player;
				Player.Column = 0x88;
				Player.X = 0x220;
				Player.Y = 0x100;
			}
		}

		/** Goes one pixel a step, or two where the game is harder and the way is free. */
		void ApproachAcross(FObjectAct& Act, int32 Off)
		{
			constexpr int32 Fast = 2;
			if (Off == 0)
			{
				return;
			}
			FObject& Object = Act.Object;
			const int8 Way = Off < 0 ? -1 : 1;
			Object.Direction = Way;
			const bool bFast =
				Act.C.S.Difficulty >= EDifficulty::Hard && Act.C.IsFree(Object.Y, static_cast<uint16>(Object.HomeX + Way * Fast) >> 2);
			Object.HomeX = static_cast<int16>(Object.HomeX + (bFast ? std::clamp(Off, -Fast, Fast) : Way));
		}
	}

	void SpawnCompanion(FObjectAct& Act, uint8 Angle, int32 Y, int32 Column)
	{
		const int32 Place = SpawnObject(Act.C, 0, Y, Column, CompanionEvent);
		if (Place >= 0)
		{
			FObject& Companion = Act.C.S.Objects[static_cast<std::size_t>(Place)];
			Companion.A = Angle;
			Companion.B = static_cast<uint8>(Act.Index);
		}
	}

	void FightFromBlocks(FObjectAct& Act)
	{
		constexpr uint8 LaughLength = 0x60;
		constexpr uint8 HitLength = 0x0f;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		Object.ShotTimer = 0;
		Object.FrameTimer = 0;
		if (Object.D < Object.Health)
		{
			Object.D = static_cast<uint8>(Object.Health);
			C.S.Boss.Followers = 0;
		}
		ShowWalls(Act);
		LaunchHunters(Act);
		if (Object.C == 0)
		{
			if ((C.S.Step & 0x3f) == 0 && C.Random(4) == 0)
			{
				Object.C = 1;
			}
			C.ShowAnimation(0, 0, 0, 0x83, 0x88, Waiting);
		}
		else
		{
			C.ShowAnimation(0, 0, (Object.C - 1) >> 3, 0x83, 0x88, Laughing);
			++Object.C;
			Object.C = Object.C > LaughLength ? uint8{0} : Object.C;
		}
		if (Object.B == 0)
		{
			Object.B = C.S.ObjectFlash[static_cast<std::size_t>(Act.Index)] != 0 ? 1 : 0;
			C.ShowAnimation(0, 0, C.S.Step >> 3, 0x8c, 0x98, Working);
		}
		else
		{
			ShowChair(C);
			++Object.B;
			Object.B = Object.B > HitLength ? uint8{0} : Object.B;
		}
	}

	void CollapseBlocks(FObjectAct& Act)
	{
		constexpr uint8 Fleeing = 6;
		constexpr uint8 FleeingToo = 5;
		constexpr uint8 Blast = 8;
		constexpr uint8 OtherBlast = 0x79;
		constexpr int16 FleesBelow = 0x51;
		constexpr int16 BlastsAbove = 0x5a;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		OpenWay(C);
		if (C.S.Boss.Fall < FleesBelow)
		{
			Act.MoveX(-1);
			if (Object.X > -0x0b)
			{
				C.ShowAnimation(0, 0, C.S.Step >> 2, 0x8c, Object.X, Fleeing);
			}
		}
		else
		{
			ShowChair(C);
			Object.X = 0x98;
		}
		if (Object.X >= 0x7d)
		{
			C.ShowAnimation(0, 0, 0, 0x83, 0x88, Waiting);
		}
		else if (Object.X > -0x14)
		{
			C.ShowAnimation(0, 0, C.S.Step >> 2, 0x83, Object.X + 0x0c, FleeingToo);
		}
		if (C.S.Boss.Fall > BlastsAbove)
		{
			for (const uint8 Animation : {Blast, OtherBlast})
			{
				const int32 Column = C.Random(0x10) + 0x98;
				const int32 Y = C.Random(0x20) + 0xc0;
				AddEffect(C, 0, Animation, Y, Column);
			}
		}
		if ((C.S.Step & 3) == 0 && --C.S.Boss.Fall == 0)
		{
			EndBoss(Act, C.S.Camera.X, C.S.Camera.Y);
		}
	}

	/** Comes down on the player in narrowing curves; its home is its place in pixels, and how wide the curves are. */
	void HuntPlayer(FObjectAct& Act)
	{
		constexpr int16 Narrowest = 0xa0;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		const FPlayer& Player = Act.Player();
		if (Object.F == 0)
		{
			Object.Health = std::min<int8>(Object.Health, 1);
			Object.HomeX = static_cast<int16>(Object.X << 2);
			const int16 OffX = static_cast<int16>(Player.X - Object.HomeX);
			const int16 OffY = static_cast<int16>(Player.Y - Object.Y);
			const int16 Across = Magnitude(OffX);
			const int16 Down = Magnitude(OffY);
			Object.HomeY = static_cast<int16>(OffY < OffX ? Across + Down / 2 : Down + Across / 2);
			Object.HomeY = static_cast<int16>(Object.HomeY + C.Random(100));
			Object.D = static_cast<uint8>(C.Random(0x40) - 0x40);
			Object.F = 1;
		}
		if (C.S.Objects[Object.B % ObjectCount].Health < 1)
		{
			Object.Health = 0;
		}
		const uint16 Breadth = static_cast<uint16>(Object.HomeY);
		ApproachAcross(Act, static_cast<int16>(Player.X - Sine(Object.D << 3, Breadth >> 2) - Object.HomeX));
		const int32 OffY = Player.Y + 10 - Cosine(Object.D << 2, Breadth / 3) - Object.Y;
		Act.MoveY(OffY < 0 ? -1 : OffY > 0 ? 1 : 0);
		++Object.D;
		if (Breadth > Narrowest)
		{
			--Object.HomeY;
		}
		Object.X = static_cast<int16>(static_cast<uint16>(Object.HomeX) >> 2);
		Act.Show(0, Object.HomeX & 3, Object.Frame, ShownAnimation(Object));
	}
}
