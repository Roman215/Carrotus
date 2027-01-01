#include "Jazz2/Play/Pushing.h"

#include <algorithm>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Poles and small trees fall over when they are shot, and lie as bridges. */
		struct FPole
		{
			static constexpr uint8 FallsOver = 0x0e;
			static constexpr uint8 Lies = 0x11;

			FStepContext& C;
			int32 Index;
			FObject& O;

			// Angles of 0x40000 to the circle; 0 stands upright.
			int32& Push() const { return O.Own[3]; }
			int32& Angle() const { return O.Own[4]; }
			int32& Speed() const { return O.Own[5]; }
			int32& Height() const { return O.Own[7]; }

			int32 Picture() const { return C.FrameAt(O.Animation, O.AnimationStep); }
			void ShowAt(int32 Turned, int32 Frame) const { C.ShowTurned(Index, O.X, O.Y, 3, Turned, 0x40, Frame, 0); }

			void Start() const
			{
				const int32 TileX = TileOf(O.X);
				const int32 TileY = TileOf(O.Y);
				const int32 Down = C.EventParameter(TileX, TileY, 0, 5);
				O.Y += (Down == 0 ? 24 : Down) * Pixel;
				O.X += (C.EventParameter(TileX, TileY, 5, -6) + 16) * Pixel;
				O.AnimationStep = 0;
				C.ShowStep(O);
				O.Counter = 0;
				Height() = C.FrameOf(O).Height;
				Angle() = 0;
				Speed() = 0;
				O.State = ObjectState::Walks;
			}

			/** Whether anything solid stands in its way, looked for at every 32nd of its height but the first. */
			bool MeetsGround() const
			{
				constexpr int32 Tests = 31;
				const int32 Across = Sine(Angle() / 0x100) * Height() / 32;
				const int32 Up = Cosine(Angle() / 0x100) * Height() / 32;
				int32 X = O.X - Across;
				int32 Y = O.Y - Up;
				for (int32 Each = 0; Each < Tests; ++Each, X -= Across, Y -= Up)
				{
					if (C.TestPoint(X, Y) != 0)
					{
						return true;
					}
				}
				return false;
			}

			void Fall() const
			{
				constexpr int32 Weight = 0x40;
				constexpr int32 LandingSound = 0x1a1;
				constexpr int32 Cloud = 2;
				O.Frame = 0;
				const int32 Frame = Picture();
				++O.Counter;
				Speed() += Push() + (Angle() > 0 ? Weight : Angle() < 0 ? -Weight : 0);
				Angle() += Speed();
				const bool bLands = MeetsGround();
				const int32 TipX = O.X - Sine(Angle() / 0x100) * Height();
				const int32 TipY = O.Y - Cosine(Angle() / 0x100) * Height();
				if (TouchSpring(C, Index, TipX, TipY) != 0)
				{
					Angle() -= Speed();
					Speed() = -Speed();
					Push() *= -2;
				}
				else if (bLands)
				{
					if (std::abs(Speed()) > 0x100)
					{
						if (O.Number == Thing::SmallTree)
						{
							C.PlaySoundAt(TipX, TipY, LandingSound);
						}
						AddEffect(C, TipX, TipY + 10 * Pixel, C.AnimationOf(AnimationSet::Ammo, Cloud));
					}
					Angle() -= Speed();
					Speed() = -(Speed() / 4);
					Push() = -(Push() / 4);
					if (std::abs(Speed()) < 0x20)
					{
						O.State = Lies;
						O.Traits = ObjectTrait::Untouched;
					}
				}
				ShowAt(Angle() / 0x400, Frame);
				LetGo(C, Index);
			}

			/** Players walk over it. */
			void Lie() const
			{
				struct FEnd
				{
					int32 X;
					int32 Y;
				};
				const int32 Frame = Picture();
				const int32 Turned = Angle() / 0x400;
				ShowAt(Turned, Frame);
				FEnd Left{O.X - Sine(Turned * 4) * C.Frame(Frame).Height, O.Y - Cosine(Turned * 4) * C.Frame(Frame).Height};
				FEnd Right{O.X, O.Y};
				if (Left.X >= Right.X)
				{
					std::swap(Left, Right);
				}
				for (FPlayer& P : C.S.Players)
				{
					if (!P.bPlays)
					{
						continue;
					}
					if (P.X > Left.X && P.X < Right.X && Right.X - Left.X >= Pixel)
					{
						const int32 Y = Wrapped(int64{(P.X - Left.X) / Pixel} * (Right.Y - Left.Y)) / ((Right.X - Left.X) / Pixel) + Left.Y;
						if (P.Y > Y - 28 * Pixel && P.Y < Y + 4 * Pixel && P.SpeedY > -Pixel)
						{
							P.Stomp = std::max(P.Stomp, 0x32);
							P.StandsHow = 1;
							P.Y = Y - 0x1b8001;
							P.StandsOn = Index;
							P.PushX = 0;
							P.PushY = 0;
							continue;
						}
					}
					if (P.StandsOn == Index)
					{
						P.StandsOn = 0;
						P.StandsHow = 0;
						P.PushX = 0;
						P.PushY = 0;
					}
				}
			}
		};
	}

	void StepPole(FStepContext& C, int32 Index)
	{
		const FPole It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			It.Start();
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			LetGo(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			LetGo(C, Index);
			break;
		case FPole::FallsOver:
			It.Fall();
			break;
		case FPole::Lies:
			It.Lie();
			break;
		case ObjectState::Frozen:
			if (O.Frozen != 0)
			{
				Thaw(O);
			}
			[[fallthrough]];
		case ObjectState::Walks:
			It.ShowAt(It.Angle() / 0x400, O.Frame);
			if (O.Number != Thing::SmallTree)
			{
				FindPushers(C, Index);
			}
			break;
		default:
			break;
		}
	}
}
