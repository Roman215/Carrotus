#include "Jazz1/Play/BossParts.h"

#include "Jazz1/Play/Effects.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 GroundRow = 14;
		constexpr uint8 Hole = 5;

		int32 SideOf(const FObject& Object)
		{
			return Object.Direction < 0 ? 7 : 0x0d;
		}

		std::size_t TileBelow(const FObject& Object)
		{
			return GridIndex(static_cast<uint16>(Object.X + SideOf(Object)) >> 3, GroundRow);
		}

		/** Its shell is gone: it leaps about until it lands where there is no hole yet. */
		void LeapWithoutShell(FObjectAct& Act)
		{
			constexpr int32 Ground = 0x1a1;
			constexpr uint8 FirstLeap = 0xf9;
			FObject& Object = Act.Object;
			const bool bLeft = Object.Direction == -1;
			Act.MoveX(bLeft ? -1 : 1);
			if (!Act.C.IsFree(Object.Y + 10, bLeft ? Object.X : Act.Width() + Object.X))
			{
				Object.Direction = bLeft ? 1 : -1;
			}
			Act.MoveY(static_cast<int8>(Object.E));
			if ((Act.C.S.Step & 3) == 0 && static_cast<int8>(Object.E) < 7)
			{
				++Object.E;
			}
			if (Object.Y > Ground)
			{
				Object.F = (Act.C.S.Grid[TileBelow(Object)] & Tile::BlockMask) != Hole ? 1 : 0;
				Object.E = FirstLeap;
			}
		}
	}

	void FightInShell(FObjectAct& Act)
	{
		constexpr uint8 NumberMask = 0x7f;
		constexpr uint8 Digs = 0x15;
		constexpr int32 Splinters = 44;
		constexpr int32 SplinterCount = 8;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Act.Event().Health / 2 < Object.Health)
		{
			Object.X = static_cast<int16>(Object.HomeX + Cosine(Object.C << 2, Object.A));
			Object.Y = static_cast<int16>(Object.HomeY + Sine(Object.C << 3, Object.B));
			++Object.C;
			Object.Direction = Object.C < 0x80 ? -1 : 1;
			return;
		}
		if ((Object.DeathLeft & NumberMask) != Object.AnimationLeft)
		{
			const FAnimation& Looks = C.Animation(ShownAnimation(Object));
			AddPiece(C, EPiece::Playing, Looks.Next, Object.Direction < 0 ? -1 : 1, 1, Looks.NextRow + Object.Y, Looks.NextColumn + Object.X);
			Object.AnimationLeft = Object.DeathLeft & NumberMask;
			Object.ShootingLeft = Object.AnimationLeft;
			Object.AnimationRight = Object.DeathRight & NumberMask;
			Object.ShootingRight = Object.AnimationRight;
		}
		Object.ShotTimer = 0;
		if (Object.F == 0)
		{
			LeapWithoutShell(Act);
			return;
		}
		++Object.F;
		if (Object.F < Digs)
		{
			Act.MoveY((C.S.Step & 3) >> 1 == 0 ? -1 : 1);
			return;
		}
		const int32 Column = Object.X + SideOf(Object);
		PutBlock(C, Hole, GroundRow, static_cast<uint16>(Column) >> 3);
		ThrowPieces(Act, Splinters, SplinterCount, Column, Object.Y + 0x1e);
		Object.F = 0;
		Act.MoveY(-8);
	}
}
