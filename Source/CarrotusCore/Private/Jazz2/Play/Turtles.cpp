#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		constexpr std::array<int32, 8> ShellSounds{0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae};
		constexpr std::array<int32, 8> LandingSounds{0x73, 0x74, 0x75, 0x76, 0x77, 0x78, 0x79, 0x7a};

		/** A sliding shell hits all it meets; it turns at them as at a wall. */
		void KnockOver(FStepContext& C, int32 Index, bool& bLeft, bool& bRight)
		{
			FObject& O = C.Object(Index);
			// The original takes the shell out of the list meanwhile, so what a hit makes may even get its place.
			O.Behaviour = EBehaviour::None;
			for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
			{
				const FObject& Other = C.Object(Each);
				if (Other.Behaviour != EBehaviour::None && (Other.Kind() == ObjectClass::Enemy || Other.Kind() == ObjectClass::Target) &&
					CountSharedPixels(C.World.Bank, O, Other) != 0)
				{
					HitObject(C, Each, {.Maker = O.Maker, .Strength = 1});
					bRight |= O.SpeedX > 0;
					bLeft |= O.SpeedX < 0;
				}
			}
			O.Behaviour = EBehaviour::TurtleShell;
		}

		/** A shell slides up slopes and flies back from walls. */
		void MeetWall(FStepContext& C, FObject& O, int32 X)
		{
			const int32 Reach = std::abs(O.SpeedX / Pixel) + 1;
			const int32 Room = C.TestColumn(X / Pixel, O.Y / Pixel - Reach + 0x10, Reach);
			if (Room < 2 || Room >= Reach)
			{
				O.X -= O.SpeedX;
				O.SpeedX = -O.SpeedX;
			}
			else
			{
				O.Y -= Reach * Pixel;
				O.SpeedX = O.SpeedX * 15 / 16;
			}
		}

		void FallAsShell(FStepContext& C, FObject& O, bool bAbove, bool bBelow)
		{
			constexpr int32 HardLanding = Pixel;
			if (bAbove && O.SpeedY < 0)
			{
				O.Y -= O.SpeedY;
				O.SpeedY = -(O.SpeedY / 2);
			}
			else if (!bBelow)
			{
				if (O.Y > C.S.WaterLevel)
				{
					O.SpeedY = std::clamp(O.SpeedY + C.S.Gravity / 4, -4 * Pixel, 4 * Pixel);
				}
				else
				{
					O.SpeedY = std::min(O.SpeedY + C.S.Gravity, 8 * Pixel);
				}
			}
			else
			{
				const int32 Room = C.TestColumn(O.X / Pixel, O.Y / Pixel, 0x10);
				O.Y += Room == 0 ? -O.SpeedY : (Room - 0x10) * Pixel;
				if (O.SpeedY > HardLanding)
				{
					C.PlaySoundAt(O, OneSoundOf(C, LandingSounds));
				}
				O.SpeedY = -(O.SpeedY / 2);
			}
		}

		void SlideShell(FStepContext& C, int32 Index)
		{
			constexpr int32 Side = 8 * Pixel;
			constexpr int32 StillHits = 0x400;
			FObject& O = C.Object(Index);
			if (O.Counter == 0)
			{
				C.PlaySoundAt(O, OneSoundOf(C, ShellSounds));
			}
			if (O.Y > C.S.WaterLevel)
			{
				O.SpeedX = O.SpeedX * 7 / 8;
				O.SpeedY = O.SpeedY * 7 / 8;
			}
			else
			{
				O.SpeedX = O.SpeedX * 63 / 64;
			}
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			const bool bAbove = C.TestPoint(O.X, O.Y - 4 * Pixel) != 0;
			const bool bBelow = C.TestPoint(O.X, O.Y + 16 * Pixel) != 0;
			bool bLeft = C.TestPoint(O.X - Side, O.Y) != 0;
			bool bRight = C.TestPoint(O.X + Side, O.Y) != 0;
			if (std::abs(O.SpeedX) > StillHits)
			{
				KnockOver(C, Index, bLeft, bRight);
			}
			if (O.SpeedX > 0 && bRight)
			{
				MeetWall(C, O, O.X + Side);
			}
			else if (O.SpeedX < 0 && bLeft)
			{
				MeetWall(C, O, O.X - Side);
			}
			FallAsShell(C, O, bAbove, bBelow);
		}
	}

	void StepTurtleShell(FStepContext& C, int32 Index)
	{
		constexpr uint8 IsKicked = 0x10;
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			O.State = ObjectState::Flies;
			O.Counter = 0;
		}
		else if (O.State == ObjectState::Defeated || O.State == ObjectState::FallsAsleep)
		{
			DeleteObject(C, Index);
		}
		else
		{
			O.Traits = 0;
		}
		O.AnimationStep = 0;
		C.ShowStep(O);
		if (O.State == IsKicked || O.State == ObjectState::Flies)
		{
			SlideShell(C, Index);
		}
		++O.Counter;
		C.Show(Index);
	}

	namespace
	{
		struct FTurtle
		{
			// Its animations.
			static constexpr int32 Bites = 0;
			static constexpr int32 Yawns = 1;
			static constexpr int32 Hides = 2;
			static constexpr int32 ComesOut = 3;
			static constexpr int32 Shell = 4;
			static constexpr int32 Walks = 7;

			FStepContext& C;
			int32 Index;
			FObject& O;

			bool IsXmas() const { return O.Number == Thing::XmasTurtle; }
			void Play(int32 Usual, int32 Xmas) const { C.PlaySoundAt(O, IsXmas() ? Xmas : Usual); }
			bool Is(int32 Number) const { return O.Animation == C.AnimationOf(O.SecondAnimation, Number); }
			void Change(int32 Number) const { O.Animation = C.AnimationOf(O.SecondAnimation, Number); }

			void WalkAgain() const
			{
				O.AnimationStep = 0;
				O.Counter = 0;
				O.State = WalksOn;
				Change(Walks);
			}

			void LoseShell() const
			{
				constexpr int32 Smoke = 0x47;
				constexpr int32 Stars = 0x07;
				for (const int32 Effect : {Smoke, Stars})
				{
					const int32 Down = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
					const int32 Aside = (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x10;
					AddEffect(C, O.X + Aside, O.Y + Down, C.AnimationOf(AnimationSet::Ammo, Effect));
				}
				C.PlaySoundAt(O, OneSoundOf(C, ShellSounds));
				O.Behaviour = EBehaviour::TurtleShell;
				O.SpeedY = -4 * Pixel;
				O.Class = ObjectClass::Target;
				Change(Shell);
				O.Traits = ObjectTrait::HasOwnHits;
				O.Health = 2;
				O.State = ObjectState::Starts;
				O.Points = 100;
				O.Number = Thing::TurtleShell;
			}

			void MeetEnds() const
			{
				constexpr int32 HidingSound = 0x1cc;
				constexpr int32 XmasHidingSound = 0x1f2;
				const EWay Way = FindWay(C, O);
				if (Way == EWay::HemmedIn)
				{
					O.State = ObjectState::HemmedIn;
				}
				if (Way != EWay::Ends)
				{
					return;
				}
				O.X -= O.SpeedX;
				O.State = Turns;
				O.Counter = 0;
				Change(Hides);
				Play(HidingSound, XmasHidingSound);
			}

			void LookForPlayer() const
			{
				constexpr int32 SeesWithin = 0x4000;
				constexpr int32 BitesWithin = 0x1900;
				constexpr int32 FearsBeyond = 0x1fa4;
				constexpr int32 JustFired = 0x14;
				const FNearest Nearest = FindPlayer(C, Index, SeesWithin);
				if (Nearest.Index < 0)
				{
					return;
				}
				const FPlayer& P = C.Player(Nearest.Index);
				// To the left it does not mind how far above or below the player is.
				if (!IsAhead(O, P.X) || (O.Direction > 0 && !IsLevelWith(O, P.Y)))
				{
					return;
				}
				if (Nearest.Distance < BitesWithin)
				{
					O.State = Chases;
				}
				else if (Nearest.Distance > FearsBeyond && P.SinceFire < JustFired)
				{
					O.State = Attacks;
				}
			}

			void Walk() const
			{
				constexpr int32 LooksAfter = 0x46;
				constexpr int32 YawnsAfter = 0x118;
				constexpr std::array<int32, 8> Steps{0x1d1, 0x1d2, 0x1d3, 0x1d4, 0x1f7, 0x1f8, 0x1f9, 0x1fa};
				O.Traits = 0;
				O.X += C.World.Templates[O.Number].SpeedX * O.Direction;
				MeetEnds();
				AnimateSlowly(C, O);
				C.Show(Index);
				if (O.Counter > LooksAfter)
				{
					LookForPlayer();
				}
				if (++O.Counter > YawnsAfter)
				{
					O.State = Rests;
					O.Counter = 0;
					O.AnimationStep = 0;
					Change(Yawns);
				}
				if ((O.Counter & 0x1f) == 1)
				{
					if (const std::size_t Sound = C.Random() & 7; Sound < 4)
					{
						C.PlaySoundAt(O, Steps[Sound + (IsXmas() ? 4 : 0)]);
					}
				}
			}

			/** While somebody shoots it sits in its shell. */
			void Hide() const
			{
				constexpr int32 HidingSound = 0x1cc;
				constexpr int32 XmasHidingSound = 0x1f2;
				constexpr int32 FearsWithin = 10000;
				if (FindPlayer(C, Index, FearsWithin).Index >= 0)
				{
					O.Traits = ObjectTrait::ThrowsBack;
					if (!Is(Hides))
					{
						O.AnimationStep = 0;
						Change(Hides);
						Play(HidingSound, XmasHidingSound);
					}
					if ((++O.Counter & 3) == 3 && ++O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
					}
					return;
				}
				O.Traits = 0;
				if (!Is(ComesOut))
				{
					O.AnimationStep = 0;
					Change(ComesOut);
				}
				if ((++O.Counter & 3) == 3 && ++O.AnimationStep >= C.FrameCount(O.Animation))
				{
					WalkAgain();
				}
			}

			void Bite() const
			{
				O.Traits = 0;
				if (!Is(Bites))
				{
					Change(Bites);
					O.AnimationStep = 0;
				}
				if ((++O.Counter & 3) != 3)
				{
					return;
				}
				++O.AnimationStep;
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					WalkAgain();
				}
				else if (O.AnimationStep == 3)
				{
					Play(0x1d0, 0x1f6);
				}
				else if (O.AnimationStep == 6)
				{
					Play(0x1cb, 0x1f1);
				}
			}

			/** It turns round inside its shell. */
			void Turn() const
			{
				constexpr std::array<int32, 4> OutSounds{0x8e, 0x8f, 0x90, 0x91};
				O.Traits = ObjectTrait::ThrowsBack;
				if (O.Counter == 0)
				{
					Play(0x1d5, 0x1fb);
				}
				if ((++O.Counter & 7) != 7)
				{
					return;
				}
				++O.AnimationStep;
				if (O.AnimationStep == 3 && Is(ComesOut))
				{
					C.PlaySoundAt(O, OneSoundOf(C, OutSounds));
				}
				if (O.AnimationStep < C.FrameCount(O.Animation))
				{
					return;
				}
				O.AnimationStep = 0;
				O.Counter = 0;
				if (Is(Hides))
				{
					O.Direction = static_cast<int8>(-O.Direction);
					O.SpeedX = -O.SpeedX;
					Change(ComesOut);
				}
				else
				{
					O.State = WalksOn;
					Change(Walks);
				}
			}

			void Yawn() const
			{
				O.Traits = 0;
				if ((++O.Counter & 7) != 7)
				{
					return;
				}
				++O.AnimationStep;
				if (O.AnimationStep == 2)
				{
					const bool bFirst = (C.Random() & 1) == 0;
					Play(bFirst ? 0x1cf : 0x1ce, bFirst ? 0x1f5 : 0x1f4);
				}
				else if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					WalkAgain();
				}
			}
		};
	}

	void StepTurtle(FStepContext& C, int32 Index)
	{
		const FTurtle It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			It.Change(FTurtle::Walks);
			StandOnGround(C, Index);
			O.Direction = 1;
			O.State = WalksOn;
			O.Traits = 0;
			break;
		case ObjectState::Defeated:
			It.LoseShell();
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case WalksOn:
			It.Walk();
			break;
		case Attacks:
			It.Hide();
			C.ShowStep(O);
			C.Show(Index);
			break;
		case Chases:
			It.Bite();
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::Frozen:
			O.Traits = 0;
			BreakOut(C, Index);
			break;
		case Turns:
			It.Turn();
			C.ShowStep(O);
			C.Show(Index);
			break;
		case Rests:
			It.Yawn();
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::HemmedIn:
			AnimateSlowly(C, O);
			C.Show(Index);
			break;
		default:
			break;
		}
	}
}
