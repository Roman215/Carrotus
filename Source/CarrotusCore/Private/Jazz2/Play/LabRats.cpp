#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		struct FLabRat
		{
			static constexpr int32 LeapsUp = 0;
			static constexpr int32 LooksAround = 1;
			static constexpr int32 Walks = 2;
			static constexpr uint8 HasLanded = 0x20;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Rounds() const { return O.Own[5]; }
			void Change(int32 Number) const { O.Animation = C.AnimationOf(AnimationSet::LabRat, Number); }

			void Squeak() const
			{
				constexpr std::array<int32, 4> Sounds{0x11a, 0x11b, 0x11c, 0};
				if ((C.Random() & 0x1f) != 0)
				{
					return;
				}
				C.Random();
				if (const int32 Sound = OneSoundOf(C, Sounds); Sound != 0)
				{
					C.PlaySoundAt(O, Sound);
				}
			}

			void WalkAbout() const
			{
				constexpr int32 RestsAfter = 0x230;
				constexpr int32 LooksAfter = 0x8c;
				constexpr int32 SeesWithin = 0x4000;
				Change(Walks);
				Walk(C, Index);
				if (++O.Counter > RestsAfter)
				{
					O.Counter = 0;
					O.AnimationStep = 0;
					O.State = Rests;
					Rounds() = static_cast<int32>(C.Random() & 3);
					return;
				}
				Squeak();
				if (O.Counter <= LooksAfter)
				{
					return;
				}
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0 && IsAhead(O, C.Player(Seen).X))
				{
					O.State = Attacks;
					O.Counter = 0;
					O.AnimationStep = 0;
					O.SpeedX = O.Direction * 3 * Pixel;
					Change(LeapsUp);
					O.Y -= 4 * Pixel;
					O.SpeedY = -3 * Pixel;
				}
			}

			void Leap() const
			{
				constexpr int32 LeapSound = 0x117;
				constexpr int32 StepsPerFrame = 6;
				constexpr int8 LastInAir = 5;
				O.X += O.SpeedX;
				if (C.TestPoint(O.X + FrontOf(C, O), O.Y - 8 * Pixel) == 1)
				{
					O.X -= O.SpeedX;
					O.SpeedX = 0;
				}
				const int32 Feet = FeetOf(C, O) + (O.SpeedY > 0 ? 4 * Pixel : 0);
				const bool bGround = C.TestPoint(O.X + 15 * Pixel, O.Y + Feet) != 0;
				if (bGround)
				{
					O.AccelerationY = 0;
					O.SpeedY = 0;
				}
				else
				{
					O.SpeedY = std::min(O.SpeedY + GravityAt(C, O.Y), 6 * Pixel);
					O.Y += O.SpeedY;
				}
				if (++O.Counter <= StepsPerFrame)
				{
					return;
				}
				O.Counter = 0;
				++O.AnimationStep;
				if (O.AnimationStep == 3)
				{
					C.PlaySoundAt(O, LeapSound);
				}
				else if (O.AnimationStep >= LastInAir)
				{
					if (bGround)
					{
						O.State = HasLanded;
					}
					else
					{
						O.AnimationStep = LastInAir;
					}
				}
			}

			void LookAround() const
			{
				constexpr int32 SoundA = 0x118;
				constexpr int32 SoundB = 0x119;
				constexpr int32 StepsPerFrame = 6;
				Change(LooksAround);
				if (++O.Counter > StepsPerFrame)
				{
					++O.AnimationStep;
					if (O.AnimationStep == 5 && IsNearPlayers(C, O.X, O.Y))
					{
						C.PlaySoundAt(O, (C.Random() & 1) == 1 ? SoundB : SoundA);
					}
					O.Counter = 0;
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.AnimationStep = 0;
					if (--Rounds() < 1)
					{
						O.State = WalksOn;
						Change(Walks);
						O.SpeedX = 0;
					}
				}
			}

			void Land() const
			{
				StandOnGround(C, Index);
				O.SpeedY = 0;
				O.SpeedX = 0;
				if (AnimateAfter(C, O, 6))
				{
					O.AnimationStep = 0;
					O.State = WalksOn;
				}
			}
		};	}

	void StepLabRat(FStepContext& C, int32 Index)
	{
		const FLabRat It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			It.Change(FLabRat::Walks);
			StandOnGround(C, Index);
			O.State = WalksOn;
			It.Rounds() = static_cast<int32>(C.Random() & 0x1f) + 0x1e;
			return;
		case WalksOn:
			It.WalkAbout();
			return;
		case ObjectState::Frozen:
			if (BreakOut(C, Index) && O.StateBefore == WalksOn)
			{
				O.SpeedX = 0;
			}
			return;
		case Attacks:
			It.Leap();
			break;
		case Rests:
			It.LookAround();
			break;
		case FLabRat::HasLanded:
			It.Land();
			break;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
