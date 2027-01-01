#include "Jazz1/Play/ObjectAct.h"

namespace Carrotus::Jazz1
{
	/** Circles overhead three times, then swoops at the player and at its home by turns. */
	void FightFromAir(FObjectAct& Act)
	{
		constexpr uint8 SwoopLength = 0x80;
		constexpr uint8 Home = 10;
		FPlayContext& C = Act.C;
		FObject& Object = Act.Object;
		if (Object.D < 3)
		{
			const int32 Angle = Object.C * 4 + 0x100;
			Object.ShotTimer = 0;
			Object.Direction = Cosine(Angle, 0x80) < 1 ? -1 : 1;
			Object.X = static_cast<int16>(Object.HomeX + Sine(Angle, 0x50));
			Object.Y = static_cast<int16>(Object.HomeY + 0x14 - Sine(Object.C * 8 + 0x300, 0x28));
			++Object.C;
			Object.D = static_cast<uint8>(Object.D + ((Object.C & 0x7f) == 0 ? 1 : 0));
			return;
		}
		if (Object.D == 3)
		{
			Object.C = 0;
			Object.D = 4;
		}
		const bool bToPlayer = Object.D == 4 || Object.D == 5;
		if (!bToPlayer && Object.D != Home)
		{
			Object.Direction = Act.Player().Column < Object.X ? -1 : 1;
			Object.D = static_cast<uint8>(Object.D + (Object.ShotTimer == 0 ? 1 : 0));
			return;
		}
		if (Object.C == 0)
		{
			const int32 Goal = bToPlayer ? static_cast<uint16>(Act.Player().X + 0x10) >> 5 : (static_cast<uint16>(Object.HomeX) + 0x50) >> 3;
			Object.E = static_cast<uint8>(Goal);
		}
		Object.ShotTimer = 1;
		if (Object.C < SwoopLength)
		{
			const int16 Before = Object.X;
			Act.MoveX(-(static_cast<int16>((Object.X - Object.E * 8) * Object.C) / SwoopLength));
			if (Object.X != Before)
			{
				Object.Direction = Object.X < Before ? -1 : 1;
			}
			const int32 Side = Object.X + (Object.X < Before ? 0 : 0x0e);
			const bool bAtWall = !C.IsFree(Object.Y + 0x14, Side) && !C.IsFree(Object.Y + 0x28, Side);
			Object.C = bAtWall ? SwoopLength : static_cast<uint8>(Object.C + 1);
		}
		if (Object.C >= SwoopLength)
		{
			Object.C = 0;
			++Object.D;
			if (Object.D > Home)
			{
				Object.D = 0;
			}
			if (Object.D == 6)
			{
				Object.ShotTimer = static_cast<uint8>(Object.ShotWait - 1);
			}
		}
	}
}
