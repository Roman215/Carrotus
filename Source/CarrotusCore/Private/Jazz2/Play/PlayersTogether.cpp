#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	void MeetPlayers(FStepContext& C, int32 Index, int32& X, int32& Y)
	{
		constexpr int32 AcrossWidth = 0x100000;
		constexpr int32 DownHeight = 0x180000;
		FPlayer& P = C.Player(Index);
		const auto LetGo = [&P]
		{
			if (P.Carries >= ObjectMaker::FirstPlayer)
			{
				P.Carries = 0;
			}
			if (P.StandsOn >= ObjectMaker::FirstPlayer)
			{
				P.StandsOn = 0;
				P.StandsHow = 0;
			}
		};
		if (P.Blinking != 0 || P.Spring != 0)
		{
			LetGo();
			return;
		}
		const EGameMode Mode = C.World.Mode;
		const bool bEnemies = Mode == EGameMode::Battle || Mode == EGameMode::CaptureTheFlag || Mode == EGameMode::TreasureHunt;
		// Who cannot be met leaves the last one's distance standing, even that of the player who moved before, as in the original.
		int32 Across = Index;
		int32& Down = C.S.LastDown;
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			FPlayer& Other = C.Player(Each);
			if (Each == Index || !Other.bPlays)
			{
				continue;
			}
			const bool bCanMeet = Other.Blinking == 0 && (Mode != EGameMode::CaptureTheFlag || Other.Team != P.Team) && Other.Health > 0;
			if (bCanMeet)
			{
				Across = Other.X - X;
				Down = Other.Y - Y;
			}
			if (!bCanMeet || std::abs(Across) >= AcrossWidth || std::abs(Down) >= DownHeight)
			{
				if (std::abs(Across) >= AcrossWidth || std::abs(Down) >= FarBelow)
				{
					LetGo();
				}
				continue;
			}
			const bool bStrikes = P.SugarRush != 0 || (P.Character == Character::Spaz && P.Special > 0x0a) || (IsJazz(P.Character) && P.Special > 0x10) ||
				(P.Character == Character::Lori && P.Special > 1);
			if (bEnemies && bStrikes)
			{
				HurtPlayer(C, Each, MakerOf(Index));
			}
			if (std::abs(Down) < std::abs(Across))
			{
				X += Across < 0 ? Across + AcrossWidth : Across - AcrossWidth;
				const int32 Both = std::abs(P.SpeedX) + std::abs(Other.SpeedX);
				Other.SpeedY = -Both;
				P.SpeedY = -Both;
				Other.SpeedX = Across < 0 ? -Both : Both;
				P.SpeedX = -Other.SpeedX;
				P.IdleTime = 0;
				Other.IdleTime = 0;
			}
			else if (Down < 0)
			{
				Y += Down + DownHeight;
				if (Other.StandsOn != MakerOf(Each) && Other.SpeedY == 0)
				{
					Other.StandsOn = MakerOf(Each);
					Other.StandsHow = 3;
					if (Mode == EGameMode::Cooperative)
					{
						P.Carries = MakerOf(Each);
					}
				}
			}
			else if (Down > 0)
			{
				Y = P.Y;
				if (P.StandsOn != MakerOf(Index))
				{
					P.StandsOn = MakerOf(Index);
					P.StandsHow = 3;
					if (Mode == EGameMode::Cooperative && Other.SpeedY == 0)
					{
						Other.Carries = MakerOf(Index);
					}
				}
				P.PushX = 0;
				P.PushY = 0;
				Other.IdleTime = 0;
				P.IdleTime = 0;
				if (P.Stomp < FPlayer::NoStomp && P.SpeedY > 0x60000)
				{
					if (bEnemies)
					{
						HurtPlayer(C, Each, MakerOf(Index));
					}
					P.SpeedY = -0x80000 - P.SpeedY / 2;
					P.AccelerationY = 0;
				}
				else
				{
					P.SpeedY = 0;
				}
				P.Stomp = std::max(P.Stomp, FPlayer::NoStomp);
				Other.AnimationHolds = 0;
				P.AnimationHolds = 0;
			}
		}
	}
}
