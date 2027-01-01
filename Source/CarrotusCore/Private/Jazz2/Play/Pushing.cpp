#include "Jazz2/Play/Pushing.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 Half = Pixel / 2;
		constexpr int32 FootApart = 12 * Pixel;

		bool IsPushable(const FObject& O)
		{
			return O.Behaviour == EBehaviour::Crate || O.Behaviour == EBehaviour::AmmoCrate || O.Behaviour == EBehaviour::BigRock ||
				O.Behaviour == EBehaviour::Monitor;
		}

		const FLoadedFrame& ShownStep(const FStepContext& C, const FObject& O)
		{
			return C.Frame(C.FrameAt(O.Animation, O.AnimationStep));
		}

		int32 HalfWidth(const FLoadedFrame& Frame)
		{
			return (Frame.Width - 4) * Half;
		}
		int32 HalfHeight(const FLoadedFrame& Frame)
		{
			return (Frame.Height - 4) * Half;
		}

		/** Whether another of them stands where one is to go. */
		bool IsTaken(FStepContext& C, int32 Index, const FLoadedFrame& Frame, int32 X, int32 Y)
		{
			for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
			{
				const FObject& Other = C.Object(Each);
				if (Each != Index && IsPushable(Other) && std::abs(Other.X - X) < HalfWidth(C.FrameOf(Other)) + HalfWidth(Frame) &&
					std::abs(Other.Y - Y) < HalfHeight(C.FrameOf(Other)) + HalfHeight(Frame))
				{
					return true;
				}
			}
			return false;
		}

		/** Puts it to a new place, unless something is in the way, and sees whether it stands. */
		void MoveTo(FStepContext& C, int32 Index, int32 X, int32 Y)
		{
			FObject& O = C.Object(Index);
			const FLoadedFrame& Frame = ShownStep(C, O);
			const int32 Aside = HalfWidth(Frame);
			if (X != O.X && C.TestPoint(X < O.X ? X - Aside : X + Aside, Y) != 0)
			{
				X = O.X;
			}
			if (IsTaken(C, Index, Frame, X, Y))
			{
				X = O.X;
				Y = O.Y;
			}
			const int32 Feet = Y + (Frame.Hot.Y + Frame.Height) * Pixel;
			const int32 Left = C.TestPoint(X - Aside, Feet);
			const int32 Right = C.TestPoint(X + Aside, Feet);
			O.State = Left == 0 && Right == 0 ? FallsDown : O.Frozen != 0 ? ObjectState::Frozen : ObjectState::Walks;
			O.X = X;
			O.Y = Y;
		}

		void StandNowhere(FPlayer& P)
		{
			P.StandsOn = 0;
			P.StandsHow = 0;
			P.PushX = 0;
			P.PushY = 0;
		}
	}

	void LetGo(FStepContext& C, int32 Index)
	{
		for (FPlayer& P : C.S.Players)
		{
			if (P.bPlays && (P.TouchedObject == Index || P.StandsOn == Index))
			{
				P.TouchedObject = 0;
				StandNowhere(P);
			}
		}
		C.Object(Index).SpeedX = 0;
	}

	int32 FindPushers(FStepContext& C, int32 Index)
	{
		constexpr int32 PushingTime = 0x3c;
		constexpr int32 Standing = 0x32;
		const FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = ShownStep(C, O);
		const int32 HalfAcross = Frame.Width * Half;
		const int32 Left = O.X - HalfAcross - 16 * Pixel;
		const int32 Right = O.X + HalfAcross + 16 * Pixel;
		const int32 Top = O.Y + (Frame.Hot.Y - 18) * Pixel;
		const int32 Bottom = Top + Frame.Height * Pixel;
		int32 Pushers = 0;
		for (FPlayer& P : C.S.Players)
		{
			if (!P.bPlays)
			{
				continue;
			}
			if (P.Y > Top + Pixel && P.Y < Bottom && P.X > Left - HalfAcross && P.X < Right + HalfAcross)
			{
				const bool bToRight = P.SpeedX >= 0 && P.X <= Left && P.X + P.SpeedX > Left - 0xc000;
				const bool bToLeft = !bToRight && P.SpeedX <= 0 && P.X >= Right && P.X + P.SpeedX < Right + 0xc000;
				if (bToRight || bToLeft)
				{
					P.SpeedX = 0;
					P.X = bToRight ? Left - 0x6000 : Right + 0x6000;
					P.AccelerationX = bToRight ? std::min(P.AccelerationX, 0) : std::max(P.AccelerationX, 0);
					Pushers += bToRight ? 1 : -1;
					P.TouchedObject = Index;
					P.PushTime = std::max(P.PushTime, PushingTime);
					P.StandsOn = Index;
					P.StandsHow = 0;
					continue;
				}
			}
			if (P.TouchedObject == Index && P.StandsOn == Index)
			{
				P.TouchedObject = 0;
				StandNowhere(P);
			}
			if (P.X > Left + 0xc000 && P.X < Right - 0xc000 && P.Y >= Top && P.Y < Wrapped(static_cast<int64>(Top) + Bottom) / 2 && P.SpeedY > -Pixel)
			{
				P.Stomp = std::max(P.Stomp, Standing);
				P.Y = Top + 0x7fff;
				P.StandsOn = Index;
				P.StandsHow = 1;
				P.PushX = O.SpeedX;
				P.PushY = 0;
			}
			else if (P.StandsOn == Index)
			{
				P.TouchedObject = 0;
				StandNowhere(P);
			}
		}
		return Pushers;
	}

	int32 Push(FStepContext& C, int32 Index, int32 Direction)
	{
		constexpr int32 Stride = 0x6000;
		constexpr int32 Dust = 0x48;
		FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = ShownStep(C, O);
		const int32 Aside = HalfWidth(Frame);
		int32 Moved = 0;
		if (Direction != 0 && C.TestPoint(Direction < 0 ? O.X - Aside : O.X + Aside, O.Y) == 0)
		{
			const int32 X = Direction < 0 ? O.X - Stride : O.X + Stride;
			if (X != 0 && !IsTaken(C, Index, Frame, X, O.Y))
			{
				Moved = X - O.X;
				O.X = X;
			}
		}
		const int32 Feet = O.Y + (Frame.Hot.Y + Frame.Height) * Pixel;
		const int32 Left = C.TestPoint(O.X - Aside, Feet);
		const int32 Right = C.TestPoint(O.X + Aside, Feet);
		if (Left == 0 && Right == 0)
		{
			O.State = FallsDown;
			return Moved;
		}
		if ((C.Random() & 0xf) == 0)
		{
			if (Direction < 0 && Right != 0)
			{
				AddEffect(C, O.X + Aside, Feet, C.AnimationOf(AnimationSet::Ammo, Dust));
			}
			else if (Direction > 0 && Left != 0)
			{
				AddEffect(C, O.X - Aside, Feet, C.AnimationOf(AnimationSet::Ammo, Dust));
			}
		}
		O.State = O.Frozen == 0 ? ObjectState::Walks : ObjectState::Frozen;
		return Moved;
	}

	int32 TouchSpring(FStepContext& C, int32 Index, int32 X, int32 Y)
	{
		constexpr int32 Aside = 8 * Pixel;
		constexpr int32 Above = 16 * Pixel;
		constexpr int32 Below = 4 * Pixel;
		constexpr uint8 SetOff = 0x0f;
		for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
		{
			FObject& Spring = C.Object(Each);
			if (Spring.Behaviour == EBehaviour::Spring && std::abs(X - Spring.X) < Aside && Y - Spring.Y > -Above && Y - Spring.Y < Below &&
				Spring.Own[3] <= Spring.Own[4] && Spring.SpeedX == 0)
			{
				Spring.State = SetOff;
				Spring.Own[1] = Index;
				Spring.Own[4] = 0;
				return Each;
			}
		}
		return 0;
	}

	void StandToPush(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Feet = O.Y + (Frame.Height + Frame.Hot.Y) * Pixel;
		int32 Y = O.Y;
		const int32 Left = C.TestPoint(O.X - FootApart, Feet);
		const int32 Right = C.TestPoint(O.X + FootApart, Feet);
		if (Left == 0 && Right == 0)
		{
			O.State = FallsDown;
			O.SpeedY += C.S.Gravity;
			Y += O.SpeedY;
		}
		MoveTo(C, Index, O.X, Y);
		if (const int32 Pushers = FindPushers(C, Index); Pushers == -1 || Pushers == 1)
		{
			O.SpeedX = Push(C, Index, Pushers);
			if (O.State == ObjectState::Frozen)
			{
				PushedTo(O) = Pushers;
			}
		}
		else if (PushedTo(O) == 0)
		{
			O.SpeedX = 0;
		}
		else
		{
			Push(C, Index, PushedTo(O));
		}
		if (TouchSpring(C, Index, O.X, O.Y) != 0)
		{
			O.State = FallsDown;
		}
		C.Show(Index);
	}

	void FallToPush(FStepContext& C, int32 Index)
	{
		constexpr int32 Fastest = 8 * Pixel;
		constexpr int32 HardLanding = 2 * Pixel;
		FObject& O = C.Object(Index);
		int32 X = O.X;
		if (TouchSpring(C, Index, O.X, O.Y) == 0)
		{
			const FLoadedFrame& Frame = C.FrameOf(O);
			const int32 Feet = O.Y + (Frame.Height + Frame.Hot.Y) * Pixel;
			const bool bLeft = C.TestPoint(O.X - FootApart, Feet) != 0;
			const bool bRight = C.TestPoint(O.X + FootApart, Feet) != 0;
			if (O.SpeedY < 0)
			{
				if (bLeft || bRight)
				{
					O.State = BreaksOpen;
				}
			}
			else if (bLeft && bRight)
			{
				if (O.SpeedY > HardLanding)
				{
					O.State = BreaksOpen;
				}
			}
			else if (bLeft || bRight)
			{
				X += bLeft ? Pixel : -Pixel;
			}
			O.SpeedY = std::clamp(O.SpeedY, -Fastest, Fastest);
			O.SpeedY += O.Y > C.S.WaterLevel ? C.S.Gravity / 4 : O.SpeedY < 0 ? 0x6000 : 0x2000;
		}
		const int32 Y = O.Y + O.SpeedY;
		if (O.State == BreaksOpen && O.Behaviour == EBehaviour::Crate)
		{
			O.X = X;
			O.Y = Y;
			return;
		}
		MoveTo(C, Index, X, Y);
		const int32 Pushers = FindPushers(C, Index);
		O.SpeedX = Pushers == -1 || Pushers == 1 ? Push(C, Index, Pushers) : 0;
		C.Show(Index);
	}
}
