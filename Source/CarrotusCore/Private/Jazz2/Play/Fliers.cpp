#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void StepBat(FStepContext& C, int32 Index)
	{
		constexpr int32 Flutters = 0;
		constexpr int32 Hangs = 1;
		constexpr int32 WakesUp = 3;
		constexpr int32 WingSound = 0x2a;
		constexpr int32 WingVolume = 0x2b;
		constexpr int32 SeesWithin = 0x4000;
		constexpr int32 ChasesWithin = 0x10000;
		FObject& O = C.Object(Index);
		int32& Victim = O.Own[2];
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = Waits;
			O.Direction = 1;
			O.Animation = C.AnimationOf(AnimationSet::Bat, Hangs);
			return;
		case ObjectState::Flies:
		{
			C.HoldSound(O, WingSound, WingVolume);
			const auto Draw = [&C] { return static_cast<int32>(C.Random() & 0x7fff); };
			const FPlayer& P = C.Player(Victim);
			const int32 Across = (P.X - O.HomeX) / Pixel;
			const int32 Down = (P.Y - O.HomeY) / Pixel;
			const bool bTooFar = Down * Down + Across * Across > ChasesWithin;
			const int32 X = bTooFar ? O.HomeX : P.X;
			const int32 Y = bTooFar ? O.HomeY : P.Y;
			if (X != O.X)
			{
				O.X += X < O.X ? Draw() * -3 : Draw() * 3;
			}
			O.Y += O.SpeedY;
			if (++O.Counter >= 8)
			{
				if (std::abs(static_cast<int64>(X) - O.X) > Pixel)
				{
					LookAt(O, X);
				}
				if (Y != O.Y)
				{
					O.SpeedY = Y < O.Y ? Draw() * -4 : Draw() * 4;
				}
				O.Counter = 0;
				C.Animate(O);
			}
			break;
		}
		case Waits:
			if ((++O.Counter & 7) != 0)
			{
				C.Show(Index);
				return;
			}
			O.Counter = 0;
			C.Animate(O);
			if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
			{
				O.State = Turns;
				Victim = Seen;
				ChangeTo(C, O, AnimationSet::Bat, WakesUp);
			}
			break;
		case ObjectState::Frozen:
			O.Own[5] = 0;
			BreakOut(C, Index);
			return;
		case Turns:
			C.HoldSound(O, WingSound, WingVolume);
			if (++O.Counter > 3)
			{
				O.Counter = 0;
				if (C.Animate(O))
				{
					O.State = ObjectState::Flies;
					O.Animation = C.AnimationOf(AnimationSet::Bat, Flutters);
				}
			}
			break;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	namespace
	{
		struct FRapier
		{
			// Its animations, and at the same time what it does one after another when it attacks.
			static constexpr int32 Stabs = 0;
			static constexpr int32 Flies = 2;
			static constexpr int32 Draws = 3;
			static constexpr int32 Stops = 4;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			int32& Phase() const { return O.Own[7]; }

			void GoOn(int32 Next, int32 Animation) const
			{
				Phase() = Next;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Rapier, Animation);
			}

			void Attack() const
			{
				constexpr int32 StabTime = 0x46;
				switch (Phase())
				{
				case 0:
					if ((++O.Counter & 3) == 0 && C.Animate(O))
					{
						O.AccelerationX = O.Direction < 0 ? -0x1000 : 0x1000;
						O.SpeedX = 0;
						O.SpeedY = 0;
						GoOn(1, Stabs);
					}
					break;
				case 1:
					O.SpeedX += O.AccelerationX;
					O.X += O.SpeedX;
					O.SpeedY += O.AccelerationY;
					O.AccelerationY = (C.Player(Victim()).Y - O.Y) / 256;
					O.Y += O.SpeedY;
					if ((++O.Counter & 7) == 0)
					{
						C.Animate(O);
					}
					if (O.Counter > StabTime)
					{
						GoOn(2, Stops);
					}
					break;
				case 2:
					O.SpeedX = O.SpeedX * 7 / 8;
					O.SpeedY = O.SpeedY * 7 / 8;
					O.X += O.SpeedX;
					O.Y += O.SpeedY;
					if ((++O.Counter & 3) == 0 && C.Animate(O))
					{
						GoOn(3, Flies);
						O.Own[3] = (O.HomeX - O.X) / 64;
						O.Own[4] = (O.HomeY - O.Y + 16 * Pixel) / 64;
						O.Direction = O.Own[3] < 0 ? -1 : 1;
					}
					break;
				case 3:
					O.X += O.Own[3];
					O.Y += O.Own[4];
					if ((++O.Counter & 7) == 0)
					{
						C.Animate(O);
					}
					if (O.Counter >= FGlide::Steps)
					{
						O.State = ObjectState::Hovers;
						O.Counter = 0;
						O.AnimationStep = 0;
					}
					break;
				default:
					Phase() = 0;
					break;
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void FlyAbout() const
			{
				constexpr int32 LooksAfter = 0x118;
				constexpr int32 SeesWithin = 0x8000;
				const auto Height = [](int32 Y) { return (Y + 0x3ffff) / (8 * Pixel); };
				O.X = Sine(O.Counter) * 0x10 + O.HomeX;
				O.Y = Cosine(O.Counter * 2) * 0x10 + O.HomeY;
				++O.Counter;
				O.Animation = C.AnimationOf(AnimationSet::Rapier, Flies);
				ShowAtTime(C, O, O.Counter / 8);
				C.Show(Index);
				if (O.Counter <= LooksAfter)
				{
					return;
				}
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					const FPlayer& P = C.Player(Seen);
					O.Direction = O.X < P.X ? 1 : -1;
					if (Height(P.Y) == Height(O.Y))
					{
						Victim() = Seen;
						O.State = ObjectState::Flies;
						GoOn(0, Draws);
					}
				}
			}
		};
	}

	void StepRapier(FStepContext& C, int32 Index)
	{
		const FRapier It{C, Index, C.Object(Index)};
		switch (It.O.State)
		{
		case ObjectState::Starts:
			It.O.State = ObjectState::Hovers;
			break;
		case ObjectState::Flies:
			It.Attack();
			break;
		case ObjectState::Hovers:
			It.FlyAbout();
			break;
		case ObjectState::Frozen:
			Thaw(It.O);
			C.Show(Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	/** Comes nearer while the player looks away, and stands still when looked at. */
	void StepSparks(FStepContext& C, int32 Index)
	{
		constexpr int32 SeesWithin = 0x10000;
		constexpr int32 Near = 16 * Pixel;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Hovers;
			break;
		case ObjectState::Frozen:
			BreakOut(C, Index);
			break;
		case ObjectState::Hovers:
		{
			const auto SlowDown = [&O]
			{
				O.SpeedX = O.SpeedX * 31 / 32;
				O.SpeedY = O.SpeedY * 31 / 32;
			};
			++O.Counter;
			if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen < 0)
			{
				SlowDown();
			}
			else
			{
				const FPlayer& P = C.Player(Seen);
				const int32 Across = P.X - O.X;
				const int32 Down = P.Y - O.Y;
				const bool bIsSeen = (Across >= 1 && P.Direction < 0) || (Across < 0 && P.Direction >= 1);
				if (!bIsSeen && (std::abs(Across) > Near || std::abs(Down) > Near))
				{
					FlyAfter(C, O, P.X, P.Y, 0x1000);
				}
				else
				{
					SlowDown();
				}
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				if (Across != 0)
				{
					O.Direction = Across < 0 ? 1 : -1;
				}
			}
			ShowAtTime(C, O, O.Counter / 6);
			C.Show(Index);
			break;
		}
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	namespace
	{
		struct FRaven
		{
			static constexpr int32 Dives = 0;
			static constexpr int32 Flies = 1;
			static constexpr int32 TurnsFrom = 0x4000;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			/** Before it dives it swings from one side of its victim to the other. */
			int32& Swing() const { return O.Own[3]; }
			int32& SwingSpeed() const { return O.Own[4]; }
			int32& DiveTo() const { return O.Own[6]; }

			void Change(int32 Number) const { O.Animation = C.AnimationOf(AnimationSet::Raven, Number); }
			void Flap() const { ShowAtTime(C, O, C.S.Steps / 6); }
			void LookAhead(int32 Speed) const
			{
				if (std::abs(Speed) > TurnsFrom)
				{
					O.Direction = Speed < 0 ? -1 : 1;
				}
			}

			void Circle() const
			{
				constexpr int32 Above = 64 * Pixel;
				constexpr int32 DiveTime = 0x8c;
				const FPlayer& P = C.Player(Victim());
				Swing() += SwingSpeed();
				if (--O.Counter < 1)
				{
					O.State = Chases;
					O.Counter = DiveTime;
					Change(Dives);
					DiveTo() = P.X - O.X;
				}
				else
				{
					const int32 Most = (C.World.Difficulty + 2) * Pixel;
					const int32 Across = std::clamp(Sine(Swing()) * 0x60 + P.X - O.X, -Most, Most);
					O.X += Across;
					O.Y += std::clamp(P.Y - Above - O.Y, -Most, Most);
					LookAhead(Across);
				}
				Flap();
				O.Y += Sine(C.S.Steps * 4);
				C.Show(Index);
			}

			void Dive() const
			{
				const int32 Most = (C.World.Difficulty + 3) * Pixel;
				O.SpeedX = std::clamp(DiveTo(), -Most, Most) / 4;
				O.SpeedY = Pixel / 2;
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				LookAhead(O.SpeedX);
				Flap();
				C.Show(Index);
				if (--O.Counter < 0 || C.Player(Victim()).Y < O.Y + 28 * Pixel)
				{
					O.State = GoesHome;
					O.Counter = 0;
					Change(Flies);
				}
			}

			void Rest() const
			{
				constexpr int32 SeesWithin = 0x9000;
				constexpr int32 CircleTime = 0xb0;
				Change(Flies);
				Flap();
				O.Y += Sine(C.S.Steps * 4);
				C.Show(Index);
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					const bool bRight = O.X < C.Player(Seen).X;
					O.State = ObjectState::Hovers;
					O.Counter = CircleTime;
					Swing() = bRight ? 0x300 : 0x100;
					SwingSpeed() = bRight ? 4 : -4;
					Victim() = Seen;
				}
			}
		};
	}

	void StepRaven(FStepContext& C, int32 Index)
	{
		const FRaven It{C, Index, C.Object(Index)};
		switch (It.O.State)
		{
		case ObjectState::Starts:
			It.O.State = Rests;
			break;
		case ObjectState::Hovers:
			It.Circle();
			break;
		case Chases:
			It.Dive();
			break;
		case Rests:
			It.Rest();
			break;
		case GoesHome:
			FlyHome(C, It.O, 0);
			It.Flap();
			C.Show(Index);
			if (IsAtHome(It.O))
			{
				It.O.State = Rests;
				It.O.Counter = 0;
			}
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}
}
