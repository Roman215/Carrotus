#include "Jazz1/Play/BossParts.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		uint8 RunAtPlayer(FObjectAct& Act)
		{
			constexpr int32 LeftEnd = 0x18;
			FObject& Object = Act.Object;
			if (Object.E == 0)
			{
				Object.E = 1;
				Object.X = Object.HomeX;
				Object.Y = static_cast<int16>(StandingY(Act));
				Object.Direction = Act.Player().Column < Object.X ? -1 : 1;
			}
			const bool bLeft = Object.Direction < 0;
			Act.MoveX(bLeft ? -1 : 1);
			if (bLeft ? Object.X < LeftEnd : !Act.C.IsFree(Object.HomeY, Object.X + 0x14))
			{
				NextPhase(Object, 1);
			}
			AdvanceEvery(Act, 4);
			return ShownAnimation(Object);
		}

		uint8 RunHome(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			uint8 Shown = 0;
			if (Object.E == 0)
			{
				Object.E = 1;
				Object.Y = static_cast<int16>(StandingY(Act));
				Object.Direction = Object.HomeX < Object.X ? -1 : 1;
			}
			if (Object.X == Object.HomeX)
			{
				NextPhase(Object, 0);
			}
			else
			{
				Object.Direction = Object.HomeX < Object.X ? -1 : 1;
				Act.MoveX(Object.Direction);
				Shown = ShownAnimation(Object);
			}
			AdvanceEvery(Act, 4);
			return Shown;
		}

		uint8 Leap(FObjectAct& Act)
		{
			constexpr int32 LeapHeight = 0x78;
			constexpr uint8 Lands = 0x3e;
			FObject& Object = Act.Object;
			uint8 Shown = 0;
			Object.ShotTimer = 0;
			if (Object.Direction != 0)
			{
				const bool bLeft = Object.Direction < 0;
				Act.MoveX(bLeft ? (Object.X > 0x18 ? -1 : 0) : Object.X < 0x80 ? 1 : 0);
				Shown = ShownAnimation(Object);
			}
			++Object.E;
			Object.Y = static_cast<int16>(StandingY(Act) - Sine(Object.E << 3, LeapHeight));
			if (Object.E == Lands)
			{
				Object.C = 5;
			}
			if (Object.E > Lands + 1)
			{
				NextPhase(Object, 2);
			}
			AdvanceEvery(Act, 16);
			return Shown;
		}
	}

	void FightByLeaping(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		uint8 Shown = 0;
		Object.FrameTimer = 0;
		switch (Object.F)
		{
		case 0:
			Shown = RunAtPlayer(Act);
			break;
		case 1:
			Object.D = static_cast<uint8>(static_cast<uint16>(Act.Player().Column) >> 3);
			Object.Direction = Object.D < static_cast<uint16>(Object.X) >> 3 ? -1 : 1;
			Object.F = 3;
			break;
		case 2:
			Shown = RunHome(Act);
			break;
		case 3:
			Shown = Leap(Act);
			break;
		default:
			break;
		}
		ShakeWhileLanding(Act, 0x14);
		Act.Show(Act.Mode, 0, Object.Frame, Shown);
	}
}
