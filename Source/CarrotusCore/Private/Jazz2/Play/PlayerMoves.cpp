#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/PlayerSpeeds.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** A player is 24 pixels wide, 12 to each side of its place, and as high as this around it. */
		constexpr int32 HalfWidth = 0x0c;
		constexpr int32 Width = 0x18;
		constexpr int32 Height = 0x18;
		constexpr int32 HeadAbove = 4;
		/** From its place down to the ground it stands on, a little less than 20 pixels. */
		constexpr int32 ToGround = 0x138001;

		bool Hangs(int32 Number)
		{
			return Number == Event::Vine || Number == Event::Hook;
		}

		/** Vines and hooks catch who comes by with its hands. */
		void CatchHold(FStepContext& C, FPlayer& P, int32 NextX, int32& NextY, int32& MoveY)
		{
			const int32 Left = NextX / Pixel - HalfWidth;
			const int32 Hands = NextY / Pixel - 0x0c;
			for (int32 Row = Hands; Row < Hands + 8; ++Row)
			{
				if (C.TestRowPastHangs(Left, Width, Row) || !C.TestRow(Left, Width, Row) || !Hangs(C.S.LastEvent))
				{
					continue;
				}
				P.Hanging = C.S.LastEvent == Event::Vine ? Hang::Vine : Hang::Hook;
				if (P.Hanging == Hang::Hook)
				{
					P.SpeedX = 0;
					P.SpeedY = 0;
				}
				if (P.SpeedY > 0x40000)
				{
					C.PlaySoundAt(P.X, P.Y, 0x66, 0, 30000);
				}
				NextY = (Row + 9) * Pixel;
				MoveY = NextY - P.Y;
				P.SpeedY = 0;
				P.AccelerationY = 0;
				return;
			}
		}

		/** The first solid row of a player at a place, counted from its head; 0 when there is none. */
		int32 FirstSolidRow(FStepContext& C, int32 Left, int32 Top, int32 MoveY)
		{
			for (int32 Row = 1; Row < Height; ++Row)
			{
				if (C.TestRowPastHangs(Left, Width, Top + Row) && !Hangs(C.S.LastEvent) && (MoveY >= 0 || C.S.LastEvent != Event::OneWay))
				{
					return Row;
				}
			}
			return 0;
		}

		/** Down a slope or a low step without leaving the ground. */
		void FollowGroundDown(FStepContext& C, FPlayer& P)
		{
			if (P.Riding != FPlayer::RidesNothing || std::abs(P.SpeedX) < Pixel || P.SpeedY <= 0)
			{
				return;
			}
			const int32 Left = P.X / Pixel - HalfWidth;
			const int32 Top = P.Y / Pixel - HeadAbove;
			const int32 Last = std::max(std::abs(P.SpeedX / Pixel) + 0x1c, 0x20);
			for (int32 Row = Height; Row < Last; ++Row)
			{
				if (C.TestRowPastHangs(Left, Width, Top + Row))
				{
					P.Slope = 1;
					P.Y = (Top + Row) * Pixel - ToGround;
					return;
				}
			}
		}

		/** Whether what is in the way is low enough to be stepped onto, with room above it. */
		bool CanStepUp(FStepContext& C, const FPlayer& P, int32 Left, int32 Top, int32 SolidRow, int32 MoveY)
		{
			if (SolidRow < 0x14 - std::abs(P.SpeedX / Pixel))
			{
				return false;
			}
			for (int32 Row = 1; Row >= SolidRow - Height; --Row)
			{
				const bool bSolid = C.TestRowPastHangs(Left, Width, Top + Row);
				const bool bThin = C.S.LastEvent == Event::OneWay || Hangs(C.S.LastEvent);
				if (bSolid && (MoveY >= 0 || !bThin))
				{
					return Row == 0;
				}
			}
			return true;
		}

		bool IsStuck(FStepContext& C, const FPlayer& P, int32 MoveY)
		{
			constexpr int32 Feet = 0x14;
			const int32 Left = P.X / Pixel - HalfWidth;
			const int32 Top = P.Y / Pixel - HeadAbove;
			for (int32 Row = 0; Row < Height; ++Row)
			{
				if (C.TestRowPastHangs(Left, Width, Top + Row) && !Hangs(C.S.LastEvent) && (C.S.LastEvent != Event::OneWay || (MoveY >= 0 && Row >= Feet)))
				{
					return true;
				}
			}
			return false;
		}

		/** Goes as far as it can in sixteen parts of the way, and one of them back. */
		void MoveUntilStopped(FStepContext& C, FPlayer& P, int32 NextX, int32 NextY, int32 MoveY)
		{
			constexpr int32 Parts = 16;
			const int32 PartX = (NextX - P.X) / Parts;
			const int32 PartY = (NextY - P.Y) / Parts;
			for (int32 Part = 0; Part < Parts && !IsStuck(C, P, MoveY); ++Part)
			{
				P.X += PartX;
				P.Y += PartY;
			}
			P.X -= PartX;
			P.Y -= PartY;
		}

		bool IsRoomBeside(FStepContext& C, int32 X, int32 Top)
		{
			constexpr int32 Tested = 0x14;
			const int32 Free = C.TestColumn(X, Top, Tested);
			return Free == 0 || Free > Tested;
		}

		/** Looks at what is around a player in its new place and stops it there. */
		void FeelAround(FStepContext& C, FPlayer& P, bool bStopped)
		{
			constexpr int32 Feet = 0x1c;
			constexpr int32 TwoTiles = 0x40;
			const int32 X = P.X / Pixel;
			const int32 Y = P.Y / Pixel;
			P.bRoomLeft = IsRoomBeside(C, X - 0x0d, Y - HeadAbove);
			P.bRoomRight = IsRoomBeside(C, X + 0x0d, Y - HeadAbove);
			if (P.Slope == 0 && ((!P.bRoomRight && P.SpeedX > 0) || (!P.bRoomLeft && P.SpeedX < 0)))
			{
				P.SpeedX = 0;
				P.AccelerationX = 0;
			}

			const int32 Left = X - HalfWidth;
			P.bRoomAbove = !C.TestRow(Left, Width, Y - 0x0c) || Hangs(C.S.LastEvent) || (P.SpeedY < 0 && C.S.LastEvent == Event::OneWay);
			if (P.Slope == 0 && !P.bRoomAbove && P.SpeedY < 0)
			{
				P.SpeedY = 0;
			}
			P.bRoomBelow = !C.TestRow(Left, Width, Y + 0x15) || (Hangs(C.S.LastEvent) && P.Hanging == 0);
			if (bStopped && P.Stomp < FPlayer::NoStomp)
			{
				P.bRoomAbove = true;
				P.SpeedY = -0x40000;
				P.bRoomBelow = false;
				P.Stomp = FPlayer::NoStomp;
			}
			if (P.bRoomBelow)
			{
				P.bHighUp = C.TestColumn(X, Y + Feet, TwoTiles) >= TwoTiles;
				return;
			}
			if (P.Slope == 0)
			{
				P.SpeedY = std::min(P.SpeedY, 0);
			}
			P.bHighUp = false;
			if (P.Stomp < FPlayer::NoStomp)
			{
				P.Stomp = FPlayer::NoStomp;
			}
			else if (P.SpeedX == 0)
			{
				if (C.TestColumn(X + P.Direction * HalfWidth, Y + Feet, TwoTiles) < TwoTiles)
				{
					P.AtEdge = 0;
				}
				else if (P.AtEdge == 0)
				{
					P.AtEdge = 1;
				}
			}
		}

		void Land(FStepContext& C, FPlayer& P, int32 SpeedXBefore, int32 SpeedYBefore)
		{
			if (const int32 Lost = std::abs(SpeedXBefore - P.SpeedX); Lost > 0x40000)
			{
				P.ShakeX = Lost / 0x2000;
			}
			if (P.bRoomBelow || P.Riding != FPlayer::RidesNothing)
			{
				return;
			}
			const int32 Lost = std::abs(SpeedYBefore - P.SpeedY);
			if (Lost <= 0x30000)
			{
				return;
			}
			C.PlaySoundAt(P.X, P.Y, 0x84);
			if (P.Stomp == FPlayer::NoStomp)
			{
				P.Shaking = -0x11;
			}
			else if (Lost > 0x50000)
			{
				AddEffect(C, P.X, P.Y + 0x100000, C.AnimationOf(AnimationSet::Ammo, 0x48));
			}
		}
	}

	void FeelSpikes(FStepContext& C, int32 Index)
	{
		const FPlayer& P = C.Player(Index);
		const int32 Left = P.X / Pixel - HalfWidth;
		const int32 Top = P.Y / Pixel - HeadAbove;
		const int32 TileX = Left / TileSize;
		const int32 TileY = Top / TileSize;
		const int32 LastTileX = (P.X / Pixel + HalfWidth) / TileSize;
		if (C.EventAt(TileX, TileY) != Event::Hurt && C.EventAt(LastTileX, TileY) != Event::Hurt && C.EventAt(TileX, TileY + 1) != Event::Hurt &&
			C.EventAt(LastTileX, TileY + 1) != Event::Hurt)
		{
			return;
		}
		for (int32 Row = 1; Row < 0x20; ++Row)
		{
			if (C.TestRowPastHangs(Left, Width, Top + Row) && C.S.LastEvent == Event::Hurt)
			{
				HurtPlayer(C, Index, 0);
				return;
			}
		}
	}

	void MovePlayer(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.VPoleTime > 0 || P.HPoleTime > 0)
		{
			P.SpeedX = 0;
			P.SpeedY = 0;
			P.AccelerationX = 0;
			P.AccelerationY = 0;
		}
		const int32 SpeedXBefore = P.SpeedX;
		const int32 SpeedYBefore = P.SpeedY;
		P.SpeedX += P.AccelerationX;
		if ((P.SpeedX < 0 && !P.bRoomLeft) || (P.SpeedX > 0 && !P.bRoomRight))
		{
			P.SpeedX = 0;
			P.AccelerationX = 0;
		}
		EnterWater(C, P);
		FMove Move = MoveOf(C, P);
		RideBelt(C, P, Move);
		FeelWind(C, P, Move);

		int32 NextX = P.X + Move.X;
		int32 NextY = P.Y + Move.Y;
		BreakScenery(C, Index, NextX, NextY);
		if (C.World.PlayerCount > 1)
		{
			MeetPlayers(C, Index, NextX, NextY);
		}
		if (P.StandsHow == 2)
		{
			const FObject& Below = C.Object(P.StandsOn);
			P.StandsX += P.SpeedX;
			NextX = Below.X + (P.StandsX & ~0xffff);
			if (P.SpeedY > -Pixel)
			{
				NextY = Below.Y + (P.StandsY & ~0xffff);
			}
		}
		if (P.DrawnToX != 0)
		{
			NextX = P.DrawnToX / 8 + NextX / 8 * 7;
			P.DrawnToX = 0;
		}
		if (C.S.bPassesWalls && P.Riding != FPlayer::RidesNothing)
		{
			P.X = NextX;
			P.Y = NextY;
			P.Hanging = 0;
			P.bRoomLeft = P.bRoomRight = P.bRoomAbove = P.bRoomBelow = true;
			return;
		}
		P.Slope = 0;
		P.WantedSpeedX = P.SpeedX;
		P.WantedSpeedY = P.SpeedY;
		P.Hanging = 0;
		NextX = NextX < P.LeftEnd ? P.LeftEnd : std::min(NextX, C.World.RightEnd());
		NextY = NextY < 0 ? 0 : std::min(NextY, C.World.BottomEnd());

		// Where the rows are tested is settled before a vine or hook moves the player.
		const int32 Left = NextX / Pixel - HalfWidth;
		const int32 Top = NextY / Pixel - HeadAbove;
		if (P.Riding == FPlayer::RidesNothing)
		{
			CatchHold(C, P, NextX, NextY, Move.Y);
		}
		bool bStopped = false;
		if (const int32 SolidRow = FirstSolidRow(C, Left, Top, Move.Y); SolidRow == 0)
		{
			P.X = NextX;
			P.Y = NextY;
			FollowGroundDown(C, P);
		}
		else if (CanStepUp(C, P, Left, Top, SolidRow, Move.Y))
		{
			P.X = NextX;
			P.Slope = -1;
			P.Y = (SolidRow + Top) * Pixel - ToGround;
			P.SpeedY = std::min(P.SpeedY, 0);
			P.AccelerationY = std::min(P.AccelerationY, 0);
		}
		else
		{
			bStopped = true;
			MoveUntilStopped(C, P, NextX, NextY, Move.Y);
		}
		FeelAround(C, P, bStopped);
		Land(C, P, SpeedXBefore, SpeedYBefore);
		if (P.StandsOn != 0 && P.StandsHow > 0)
		{
			if (P.bRoomBelow && P.SpeedY > 0)
			{
				P.SpeedY = 0;
			}
			P.bRoomBelow = false;
			P.bHighUp = false;
		}
		FeelSpikes(C, Index);
		MeetTile(C, Index);
	}
}
