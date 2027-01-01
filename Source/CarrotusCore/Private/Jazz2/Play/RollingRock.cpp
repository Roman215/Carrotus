#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The great stone balls that a zone sets rolling. Players can stand on them and push them. */
		struct FRock
		{
			static constexpr uint8 Shakes = 0x10;
			static constexpr uint8 Lies = 0x11;

			FStepContext& C;
			int32 Index;
			FObject& O;

			/** 1024 to the circle. */
			int32& Angle() const { return O.Own[2]; }
			int32& Spin() const { return O.Own[3]; }
			/** The step in which it last ran into another. */
			int32& LastKnock() const { return O.Own[8]; }

			void Start() const
			{
				O.Animation = C.AnimationOf(AnimationSet::RollingRock, 0);
				O.Y += 12 * Pixel;
				O.Frame = C.FrameAt(O.Animation, 0);
				Angle() = static_cast<int32>(C.Random() & 0x3ff);
				Spin() = 4;
				O.State = ObjectState::Walks;
				O.Own[5] = Parameter(0, 8);
				O.Counter = 0;
			}
			int32 Parameter(int32 Shift, int32 Bits) const { return C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), Shift, Bits); }

			/** The screens of all who are near shake. */
			void ShakeScreens(int32 Most, int32 Part) const
			{
				constexpr int32 FeltWithin = 160000;
				for (FPlayer& P : C.S.Players)
				{
					if (const int32 Distance = SquareTo(P.X, P.Y); P.bPlays && Distance < FeltWithin)
					{
						P.Shaking = -std::min((FeltWithin - Distance) / Part, Most);
					}
				}
			}
			int32 SquareTo(int32 X, int32 Y) const
			{
				const int32 Across = (X - O.X) / Pixel;
				const int32 Down = (Y - O.Y) / Pixel;
				return Down * Down + Across * Across;
			}

			void Shake() const
			{
				constexpr int32 ShakeTime = 0x28;
				if (O.Counter == 0)
				{
					ShakeScreens(ShakeTime, 0x800);
				}
				if (++O.Counter < ShakeTime)
				{
					O.Y += Sine((C.S.Steps & 0x1f) * 0x20);
					O.X += Sine((C.S.Steps & 0xf) * 0x40);
					Angle() += static_cast<int32>(C.Random() & 7) - 3;
					return;
				}
				O.SpeedX = Parameter(8, -4) * 0x8000;
				O.SpeedY = Parameter(0x0c, -4) * 0x8000;
				O.AccelerationX = O.SpeedX < 0 ? -0x1000 : 0x1000;
				O.State = ObjectState::Flies;
				O.Counter = 0;
			}

			void Land(bool bUpright, bool bSideways) const
			{
				constexpr int32 LoudFrom = 2 * Pixel;
				constexpr int32 RollSound = 0x197;
				constexpr int32 RollRate = 4000;
				const int32 Force = (bUpright ? std::abs(O.SpeedY / 0x2000) : 0) + (bSideways ? std::abs(O.SpeedX / 0x2000) : 0);
				ShakeScreens(Force, 0x1000);
				Spin() = std::abs(O.SpeedY) > 0x18000 ? 0x10 : 8;
				if (std::abs(O.SpeedX) > LoudFrom || std::abs(O.SpeedY) > LoudFrom)
				{
					C.PlaySoundAt(O, RollSound, std::abs(O.SpeedX) / 0x4000 + std::abs(O.SpeedY) / 0x2000, RollRate);
				}
			}

			void Roll() const
			{
				constexpr int32 Fastest = 3 * Pixel;
				constexpr int32 LiesBelow = 0x8000;
				O.X += O.SpeedX;
				O.SpeedX = std::clamp(O.SpeedX + O.AccelerationX, -Fastest, Fastest);
				O.Y += O.SpeedY;
				const auto Test = [this](int32 Across, int32 Down) { return C.TestPoint(O.X + Across * Pixel, O.Y + Down * Pixel); };
				// A place outside the level counts against two that are solid.
				const int32 Above = Test(0, -33);
				const int32 Below = Test(-4, 36) + Test(4, 36);
				const int32 Left = Test(-4, 33) + Test(-19, 19) + Test(-36, 0);
				const int32 Right = Test(4, 33) + Test(19, 19) + Test(36, 0);
				if (Below < 1)
				{
					O.SpeedY += O.Y > C.S.WaterLevel ? C.S.Gravity / 4 : C.S.Gravity;
				}
				const bool bUpright = (O.SpeedY < 0 && Above > 0) || (O.SpeedY > 0 && Below > 0);
				const bool bSideways = (O.SpeedX < 0 && Left > 0) || (O.SpeedX > 0 && Right > 0);
				if (bSideways)
				{
					O.SpeedX = -(O.SpeedX / 2);
					O.AccelerationX = -(O.AccelerationX / 2);
				}
				if (bUpright)
				{
					O.Y -= O.SpeedY;
					O.SpeedY = -(O.SpeedY / 2);
				}
				if (bUpright || bSideways)
				{
					Land(bUpright, bSideways);
				}
				if (std::abs(O.SpeedX) < LiesBelow)
				{
					O.SpeedX = 0;
					O.SpeedY = 0;
					O.X = (O.X + 0x7fff) & ~0xffff;
					O.Y = (O.Y + 0x7fff) & ~0xffff;
					O.State = Lies;
				}
				if (LastKnock() != C.S.Steps)
				{
					KnockOthers();
				}
				Angle() -= Spin() * O.SpeedX / 0x20000;
				Spin() = std::max(Spin() - 1, 3);
			}

			/** Two that meet fly apart, each as fast as both were on average. */
			void KnockOthers() const
			{
				constexpr int32 Touches = 0x1564;
				constexpr int32 Starts = 0x8000;
				for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
				{
					FObject& Other = C.Object(Each);
					if (Other.Behaviour != EBehaviour::RotatingRock || Each == Index || Other.State == Shakes || SquareTo(Other.X, Other.Y) >= Touches)
					{
						continue;
					}
					const int32 Across = (Other.X - O.X) / Pixel;
					const int32 Speed = (std::abs(Other.SpeedX) + std::abs(O.SpeedX)) / 2;
					const int32 Sideways = Across < 0 ? -1 : 1;
					Other.Own[8] = C.S.Steps;
					Other.SpeedX = Sideways * Speed;
					Other.AccelerationX = Sideways * std::abs(Other.AccelerationX);
					if (Speed > Starts)
					{
						Other.State = ObjectState::Flies;
					}
					LastKnock() = C.S.Steps;
					const int32 Back = Across < 1 ? 1 : -1;
					O.SpeedX = Back * Speed;
					O.AccelerationX = Back * std::abs(O.AccelerationX);
				}
			}

			/** Who runs against it is slowed down, and the rock begins to roll away; false for those who stand right over it. */
			bool PushFromSide(FPlayer& P, int32 Across) const
			{
				if (Across == 0)
				{
					return false;
				}
				const int32 Away = Across < 0 ? 1 : -1;
				if (P.SpeedX * Away < 0)
				{
					P.TouchedObject = 0;
				}
				else
				{
					P.TouchedObject = Index;
					P.SpeedX /= 2;
					if (Away > 0 && O.SpeedX < 1)
					{
						O.State = ObjectState::Flies;
						O.SpeedX += Pixel;
					}
					else if (Away < 0 && O.SpeedX > -1)
					{
						O.State = ObjectState::Flies;
						O.SpeedX = -Pixel;
					}
				}
				P.DrawnToX = O.X - Away * 40 * Pixel;
				return true;
			}

			bool CarryOnTop(FPlayer& P, int32 Across) const
			{
				const int32 Y = O.Y + (Sine(Across * 0x100 / 0x28 + 0x100) + 0x8000) * -0x28;
				if (P.Y < Y - Pixel || P.Y >= Y + 7 * Pixel)
				{
					return false;
				}
				P.Y = Y;
				P.StandsOn = Index;
				P.StandsHow = 1;
				P.PushX = 0;
				P.PushY = 0;
				P.TouchedObject = 0;
				return true;
			}

			void MeetPlayers() const
			{
				constexpr int32 Reach = 0x28;
				constexpr int32 Touches = 0xe10;
				bool bMetOne = false;
				for (FPlayer& P : C.S.Players)
				{
					if (!P.bPlays)
					{
						continue;
					}
					const int32 Across = (P.X - O.X) / Pixel;
					const int32 Down = (P.Y - O.Y) / Pixel;
					if (std::abs(Across) < Reach && SquareTo(P.X, P.Y) < Touches)
					{
						if (Down >= -0x13)
						{
							bMetOne |= PushFromSide(P, Across);
						}
						else if (Down < -0x14)
						{
							bMetOne |= CarryOnTop(P, Across);
						}
					}
					// Once it has met one, the players after that one are never let go.
					if (!bMetOne && (P.StandsOn == Index || P.TouchedObject == Index))
					{
						P.StandsOn = 0;
						P.StandsHow = 0;
						P.TouchedObject = 0;
					}
				}
			}
		};
	}

	void StepRotatingRock(FStepContext& C, int32 Index)
	{
		const FRock It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		if (O.State == ObjectState::Starts)
		{
			It.Start();
		}
		if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
		}
		else
		{
			O.Frozen = 0;
		}
		if (O.State == FRock::Shakes)
		{
			It.Shake();
		}
		else if (O.State == ObjectState::Flies)
		{
			It.Roll();
		}
		C.ShowTurned(Index, O.X, O.Y, 3, It.Angle() / 4, 0x40, O.Frame, 0);
		It.MeetPlayers();
	}
}
