#include "Jazz1/Play/ObjectAct.h"

#include "Jazz1/Play/Effects.h"
#include "Jazz1/Play/Shots.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 LeftEnd = 0x10;
		constexpr uint8 WalksLeft = 1;
		constexpr uint8 WalksRight = 2;
		constexpr uint8 Vanishes = 3;
		constexpr uint8 Appears = 4;
		constexpr uint8 AimsLeft = 5;
		constexpr uint8 AimsRight = 6;
		constexpr uint8 FiresLeft = 0x7e;
		constexpr uint8 FiresRight = 0x7f;

		/** Its frame and its next ways are kept in its event, so another of the same event goes on where it stood. */
		struct FFire
		{
			FObjectAct& Act;
			uint16 Frame;
			uint8 Shown = 0;

			bool Begin()
			{
				if (Act.Object.E != 0)
				{
					return false;
				}
				Act.Object.E = 1;
				Frame = 0;
				return true;
			}
			void End(uint8 Phase)
			{
				Act.Object.E = 0;
				Act.Object.F = Phase;
			}
			void Advance() { Frame = static_cast<uint16>(Frame + ((Act.C.S.Step & 3) == 0 ? 1 : 0)); }
		};

		void Breathe(FFire& Fire, bool bRight)
		{
			constexpr uint8 FlameLeft = 0x7d;
			constexpr uint8 FlameRight = 0x7c;
			FPlayContext& C = Fire.Act.C;
			FObject& Object = Fire.Act.Object;
			Fire.Shown = bRight ? FiresRight : FiresLeft;
			--Object.D;
			Fire.Frame = Object.D == 0 ? 4 : C.S.Step & 1;
			if ((C.S.Step & 7) == 0)
			{
				AddPiece(C, EPiece::Animation, bRight ? FlameRight : FlameLeft, 0, 0, Object.Y + 0x10, Object.X + (bRight ? 6 : 2));
				Jazz1::Fire(C, false, Object.ShotKind, bRight ? 1 : -1, Object.Y + 0x16, Object.X + (bRight ? 6 : 0));
			}
		}

		/** Aims, breathes fire, and moves over: seen by one turn, unseen by the other. */
		void Stand(FFire& Fire, bool bRight, uint8& Turn, bool bVanishNow, uint8 Vanishing, uint8 Walking)
		{
			constexpr uint8 BreathLength = 0x20;
			FObject& Object = Fire.Act.Object;
			const FPlayer& Player = Fire.Act.Player();
			if (Object.D != 0)
			{
				// Who is behind it and does not duck is not safe there in the harder games.
				const bool bBehind = bRight ? Player.Column < Object.X : Object.X < Player.Column;
				Breathe(Fire, bRight != (Fire.Act.C.S.Difficulty >= EDifficulty::Hard && bBehind && !Player.bCrouches));
				return;
			}
			Fire.Advance();
			if (Fire.Frame == 3)
			{
				Object.D = BreathLength;
				Fire.Shown = bRight ? FiresRight : FiresLeft;
				Fire.Frame = 0;
			}
			else
			{
				Fire.Shown = bRight ? AimsRight : AimsLeft;
			}
			if (Fire.Frame == 6)
			{
				Turn = bRight == bVanishNow ? 1 : 0;
				Fire.End(bVanishNow ? Vanishing : Walking);
				Fire.Frame = 5;
			}
		}

		void PlayOnce(FFire& Fire, uint8 Animation, uint8 Next)
		{
			Fire.Shown = Animation;
			Fire.Advance();
			if (Fire.Act.C.Animation(Animation).FrameCount == Fire.Frame)
			{
				Fire.End(Next);
				--Fire.Frame;
			}
		}

		void WalkOver(FFire& Fire, bool bRight, uint8 Next)
		{
			FObject& Object = Fire.Act.Object;
			Fire.Shown = bRight ? WalksRight : WalksLeft;
			Fire.Act.MoveX(bRight ? 1 : -1);
			Fire.Advance();
			if (Object.X == (bRight ? Object.HomeX : LeftEnd))
			{
				Fire.End(Next);
			}
		}
	}

	void FightWithFire(FObjectAct& Act)
	{
		FObject& Object = Act.Object;
		FEvent& Event = Act.Event();
		FFire Fire{Act, Event.Frame};
		Object.ShotTimer = 0;
		Object.FrameTimer = 0;
		switch (Object.F)
		{
		case 0:
			if (Fire.Begin())
			{
				Object.X = Object.HomeX;
				Object.Y = static_cast<int16>(Object.HomeY - 0x0c);
				Object.Direction = -1;
			}
			Stand(Fire, false, Event.B, Event.B == 1, 1, 3);
			break;
		case 1:
			Fire.Begin();
			PlayOnce(Fire, Vanishes, 2);
			break;
		case 2:
			if (Fire.Begin())
			{
				Object.X = LeftEnd;
			}
			PlayOnce(Fire, Appears, 4);
			break;
		case 3:
			WalkOver(Fire, false, 4);
			break;
		case 4:
			if (Fire.Begin())
			{
				Object.Direction = 1;
			}
			Stand(Fire, true, Event.A, Event.A == 0, 5, 7);
			break;
		case 5:
			Fire.Begin();
			PlayOnce(Fire, Vanishes, 6);
			break;
		case 6:
			if (Fire.Begin())
			{
				Object.X = Object.HomeX;
			}
			PlayOnce(Fire, Appears, 0);
			break;
		case 7:
			WalkOver(Fire, true, 0);
			break;
		default:
			break;
		}
		Act.Show(Act.Mode, 0, Fire.Frame, Fire.Shown);
		Event.Frame = static_cast<uint8>(Fire.Frame);
	}
}
