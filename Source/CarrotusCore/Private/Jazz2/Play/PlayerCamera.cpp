#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		int32 InsideLevel(int32 Camera, int32 End, int32 ViewSize)
		{
			return Camera < 0 ? 0 : std::min(Camera, End - ViewSize * Pixel);
		}

		/** Looks further ahead the faster the player goes, and comes back sooner when it turns round. */
		void LookAhead(FPlayer& P)
		{
			int32 Wanted = 0;
			int32 Rate = Pixel;
			const int32 Way = P.SpeedX > 0x8000 ? 1 : P.SpeedX < -0x8000 ? -1 : 0;
			if (Way != 0)
			{
				if (P.StickX * Way > 0)
				{
					Wanted = P.SpeedX * 8;
					Rate = P.CameraAhead * Way < 0 ? 0x20000 : Pixel;
				}
				else
				{
					const bool bLooksThere = Way > 0 ? P.Direction >= 0 : P.Direction < 1;
					Rate = bLooksThere ? 0x20000 : 0x40000;
				}
			}
			if (P.CameraAhead == 0 && std::abs(Wanted) < Rate * 2)
			{
				Wanted = 0;
			}
			P.CameraAhead = P.CameraAhead < Wanted ? std::min(P.CameraAhead + Rate, Wanted) : std::max(P.CameraAhead - Rate, Wanted);
		}

		void Shake(FStepContext& C, FPlayer& P)
		{
			if (P.Shaking == 0)
			{
				P.ShakeX = 0;
				P.ShakeY = 0;
			}
			else if (P.Shaking > 0 || P.LookOffset == 0)
			{
				P.Shaking = Nearer(P.Shaking);
				P.ShakeX = static_cast<int32>(C.Random() & 0x7fff) * 4;
				P.ShakeY = static_cast<int32>(C.Random() & 0x7fff) * P.Shaking * 4;
			}
		}

		void FollowPlayer(FStepContext& C, FPlayer& P)
		{
			const int32 Width = C.World.ViewWidth;
			const int32 Height = C.World.ViewHeight;
			LookAhead(P);
			Shake(C, P);
			P.CameraX = P.CameraAhead + P.ShakeX - Width * (Pixel / 2) + P.X;
			if (P.LeftEnd != 0)
			{
				P.CameraLeftEnd = std::min(P.CameraLeftEnd, C.World.RightEnd() - Width * Pixel);
				P.CameraLeftEnd = P.CameraLeftEnd < P.LeftEnd - Pixel ? P.CameraLeftEnd + Pixel : P.LeftEnd;
				P.CameraX = P.CameraX < P.CameraLeftEnd ? P.CameraLeftEnd : std::min(P.CameraX, C.World.RightEnd() - Width * Pixel);
			}
			else
			{
				P.CameraX = InsideLevel(P.CameraX, C.World.RightEnd(), Width);
			}
			P.CameraY = InsideLevel(P.Y + (P.LookOffset - Height / 2) * Pixel + P.ShakeY, C.World.BottomEnd(), Height);
			if (P.CameraJumps == 0)
			{
				P.CameraX = P.CameraXBefore / 2 + P.CameraX / 2;
				P.CameraY = P.CameraYBefore / 2 + P.CameraY / 2;
			}
			else
			{
				--P.CameraJumps;
			}
			P.CameraXBefore = P.CameraX;
			P.CameraYBefore = P.CameraY;
		}

		/** To a place and back again, each way in 32 steps. */
		void Travel(const FPlayWorld& World, FPlayer& P)
		{
			constexpr int32 Steps = 32;
			constexpr int32 GoesBack = -99;
			const int32 FromX = -World.ViewWidth * (Pixel / 2) - P.CameraX;
			const int32 FromY = -World.ViewHeight * (Pixel / 2) - P.CameraY;
			if (P.CameraTravel < GoesBack)
			{
				P.CameraTravel = 1 - Steps;
				P.CameraTravelX = (FromX + P.X) / Steps;
				P.CameraTravelY = (FromY + P.Y) / Steps;
			}
			else if (P.CameraTravel == 1)
			{
				P.CameraTravel = 2;
				P.CameraTravelX = (FromX + P.CameraTravelX) / Steps;
				P.CameraTravelY = (FromY + P.CameraTravelY) / Steps;
			}
			else
			{
				++P.CameraTravel;
				if (P.CameraTravel <= Steps)
				{
					P.CameraX += P.CameraTravelX;
					P.CameraY += P.CameraTravelY;
				}
			}
			P.CameraX = InsideLevel(P.CameraX, World.RightEnd(), World.ViewWidth);
			P.CameraY = InsideLevel(P.CameraY, World.BottomEnd(), World.ViewHeight);
		}
	}

	void StepCamera(FStepContext& C, int32 Index)
	{
		constexpr int32 ArrivesAfter = 0x40;
		FPlayer& P = C.Player(Index);
		if (C.S.LevelEnd == ELevelEnd::NotYet)
		{
			if (P.CameraTravel == 0)
			{
				FollowPlayer(C, P);
			}
			else
			{
				Travel(C.World, P);
			}
			return;
		}
		const int32 AwayX = P.X - C.World.ViewWidth * (Pixel / 2) - P.CameraX;
		const int32 AwayY = P.Y - C.World.ViewHeight * (Pixel / 2) - P.CameraY;
		const int32 Share = C.S.LevelEndSteps < ArrivesAfter ? 4 : 1;
		P.CameraX = InsideLevel(P.CameraX + AwayX / Share, C.World.RightEnd(), C.World.ViewWidth);
		P.CameraY = InsideLevel(P.CameraY + AwayY / Share, C.World.BottomEnd(), C.World.ViewHeight);
	}
}
