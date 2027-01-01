#include "Jazz1/Play/BossParts.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr uint8 PhaseLength = 200;

		/** Counts its phase in E, and goes on to the next one when it is over. */
		void CountPhase(FObject& Object, uint8 Next)
		{
			++Object.E;
			if (Object.E > PhaseLength)
			{
				NextPhase(Object, Next);
			}
		}

		void AccelerateDown(FObjectAct& Act)
		{
			if ((Act.Object.E & 3) == 0)
			{
				++Act.Object.D;
			}
		}

		/** Pulls the player's speed to that of the wind the big one makes. */
		void Blow(FPlayer& Player, int16 Wind)
		{
			Player.SpeedX = static_cast<int16>(Player.SpeedX + (Player.SpeedX < Wind ? 1 : Player.SpeedX > Wind ? -1 : 0));
		}

		uint8 StormAcross(FObjectAct& Act)
		{
			constexpr int32 LeftEnd = 0x28;
			FObject& Object = Act.Object;
			if (Object.E == 0)
			{
				Object.E = 1;
				Object.X = Object.HomeX;
				Object.Y = static_cast<int16>(StandingY(Act));
				Object.Direction = -1;
			}
			Act.MoveX(-1);
			AdvanceEvery(Act, 5);
			if (Object.X < LeftEnd)
			{
				NextPhase(Object, 1);
			}
			return 1;
		}

		uint8 LeapToWall(FObjectAct& Act)
		{
			constexpr uint8 InAir = 0x0c;
			constexpr uint8 Shooting = 4;
			FObject& Object = Act.Object;
			uint8 Shown = 0;
			if (Object.E == 0)
			{
				Object.D = static_cast<uint8>(-9);
				Object.Direction = -1;
			}
			if (Object.Direction == -1)
			{
				Act.MoveY(static_cast<int8>(Object.D));
				Act.MoveX(Object.X > 0 ? -1 : 0);
				AccelerateDown(Act);
				Shown = InAir;
				Object.Frame = static_cast<int8>(Object.D) < 0 ? 0 : 1;
			}
			if (Object.X == 0 && !Act.C.IsFree(Act.C.Animation(InAir).Height + Object.Y, Object.X))
			{
				if (Object.Direction == -1)
				{
					Object.C = 5;
				}
				Object.Direction = 1;
				Shown = Shooting;
				Object.Frame = 0;
			}
			else
			{
				Object.ShotTimer = 0;
			}
			CountPhase(Object, 2);
			return Shown;
		}

		uint8 LeapBack(FObjectAct& Act)
		{
			constexpr uint8 Rising = 0x0c;
			constexpr uint8 Falling = 0x0d;
			constexpr int32 RightEnd = 0x50;
			FObject& Object = Act.Object;
			if (Object.E == 0)
			{
				Object.D = static_cast<uint8>(-3);
			}
			Object.ShotTimer = 0;
			Act.MoveY(static_cast<int8>(Object.D));
			Act.MoveX(Object.X < RightEnd ? 1 : 0);
			AccelerateDown(Act);
			const bool bRises = static_cast<int8>(Object.D) < 0;
			Object.Frame = bRises ? 0 : 1;
			if (Object.HomeY - 100 < Object.Y && !Act.C.IsFree(Act.C.Animation(Falling).Height + Object.Y, Object.X))
			{
				Object.E = PhaseLength;
				Object.C = 4;
			}
			CountPhase(Object, 3);
			return bRises ? Rising : Falling;
		}

		uint8 BlowPlayer(FObjectAct& Act)
		{
			constexpr uint8 BlowingLeft = 0x10;
			constexpr uint8 BlowingRight = 0x11;
			FObject& Object = Act.Object;
			if (Object.E < 4)
			{
				Act.ShakeUpAndDown(0x14);
			}
			Object.Y = static_cast<int16>(StandingY(Act));
			Object.Frame = 0;
			const bool bRight = Object.X + 8 < Act.Player().Column;
			Object.Direction = bRight ? 1 : -1;
			for (int32 Index = 0; Index < Act.C.S.PlayerCount; ++Index)
			{
				FPlayer& Player = Act.C.S.Of(Index).Player;
				const bool bLow = Object.HomeY - 0x20 < Player.Y;
				if (bLow && (bRight ? Object.X + 8 < Player.Column : Player.Column < Object.X))
				{
					Blow(Player, bRight ? -2 : 2);
				}
			}
			CountPhase(Object, 4);
			return bRight ? BlowingRight : BlowingLeft;
		}

		uint8 StormBack(FObjectAct& Act)
		{
			FObject& Object = Act.Object;
			if (Object.E == 0)
			{
				Object.Direction = 1;
			}
			Act.MoveX(1);
			AdvanceEvery(Act, 5);
			if (Object.HomeX <= Object.X)
			{
				NextPhase(Object, 0);
			}
			return 2;
		}
	}

	void FightByStorming(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		uint8 Shown = 0;
		Object.FrameTimer = 0;
		switch (Object.F)
		{
		case 0:
			Shown = StormAcross(Act);
			break;
		case 1:
			Shown = LeapToWall(Act);
			break;
		case 2:
			Shown = LeapBack(Act);
			break;
		case 3:
			Shown = BlowPlayer(Act);
			break;
		case 4:
			Shown = StormBack(Act);
			break;
		default:
			break;
		}
		ShakeWhileLanding(Act, 0x14);
		Act.Show(Act.Mode, 0, Object.Frame, Shown);
	}
}
