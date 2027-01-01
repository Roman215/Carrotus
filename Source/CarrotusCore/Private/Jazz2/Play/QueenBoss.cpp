#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Nothing hurts her; she has to be brought to step back until she falls onto a spring. */
		struct FQueen
		{
			static constexpr uint8 StepsBack = 0x0e;
			static constexpr uint8 FliesUp = 0x0f;
			static constexpr uint8 IsFalling = 0x13;
			static constexpr uint8 Totters = 0x14;
			static constexpr uint8 Screams = 0x16;
			static constexpr uint8 Stands = 0x1c;
			static constexpr uint8 DropsBrick = 0x1d;

			enum EPart : int32
			{
				Scream = 0,
				Totter = 1,
				Fall = 2,
				Stand = 3,
				Brick = 4,
				FlyUp = 5,
				CallBrick = 6,
				StepBack = 7,
			};

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Patience() const { return O.Own[2]; }
			/** Hits since she stepped back last. */
			int32& Hits() const { return O.Own[7]; }
			int32& StepsLeft() const { return O.Own[8]; }

			void Change(EPart Part) const { O.Animation = C.AnimationOf(AnimationSet::Queen, Part); }
			void ShowNow() const
			{
				C.ShowStep(O);
				C.Show(Index);
			}
			void ShowFlying(EPart Part) const
			{
				Change(Part);
				ShowAtTime(C, O, C.S.Steps / 6);
				C.Show(Index);
			}
			void Begin(uint8 State) const
			{
				O.State = State;
				O.AnimationStep = 0;
				O.Counter = 0;
			}
			void ReturnToStand(int32 Time) const
			{
				O.State = Stands;
				Patience() = Time;
			}

			void Wait() const
			{
				constexpr int32 Above = 160 * Pixel;
				constexpr int32 Before = 480 * Pixel;
				constexpr int32 HitsToStep = 3;
				Change(Stand);
				if (AnimateAfter(C, O, 5))
				{
					O.AnimationStep = 0;
				}
				ShowNow();
				const bool bSeen = std::ranges::any_of(C.S.Players, [this](const FPlayer& P) { return P.bPlays && P.Y > O.HomeY - Above && P.X > O.HomeX - Before; });
				if (!bSeen || (--Patience() >= 0 && Hits() < HitsToStep))
				{
					return;
				}
				if (Hits() < HitsToStep)
				{
					Begin((C.Random() & 1) != 0 ? Screams : DropsBrick);
				}
				else if (const uint32 Luck = C.Random() & 7; Luck < 5)
				{
					Begin(StepsBack);
					Hits() = 0;
					StepsLeft() = 2;
				}
				else
				{
					Begin(Luck == 7 ? DropsBrick : Screams);
				}
			}

			void Step() const
			{
				constexpr int32 Width = 8 * Pixel;
				Change(StepBack);
				if (AnimateAfter(C, O, 4))
				{
					O.AnimationStep = 0;
					if (--StepsLeft() < 1)
					{
						ReturnToStand(0x46);
					}
					else
					{
						const int32 X = O.X;
						O.X += Width;
						if (C.TestPoint(X + 18 * Pixel, O.Y + 32 * Pixel) == 0)
						{
							O.State = Totters;
							O.SpeedX = 0;
							O.SpeedY = 0;
						}
					}
				}
				ShowNow();
			}

			void LoseBalance() const
			{
				Change(Totter);
				if (++O.Counter > 5)
				{
					O.Counter = 0;
					if (AnimateToEnd(C, O))
					{
						O.State = IsFalling;
						O.SpeedX = 4 * Pixel;
						O.SpeedY = 0;
						O.X += 2 * Pixel;
					}
				}
				ShowNow();
			}

			void FallDown() const
			{
				constexpr int32 SpringNear = 0x900;
				constexpr int32 SpringSound = 0x16f;
				O.SpeedX = O.SpeedX * 0xf / 16;
				O.X += O.SpeedX;
				O.SpeedY += C.S.Gravity;
				O.Y += O.SpeedY;
				if (const int32 Spring = FindObject(C, O.X, O.Y, SpringNear, Thing::RedSpring); Spring >= 0 && C.Object(Spring).Y < O.Y)
				{
					C.PlaySoundAt(O, SpringSound, 0x7f);
					O.State = FliesUp;
					O.SpeedY = -8 * Pixel;
					O.SpeedX = 0;
					Patience() = 0;
				}
				ShowFlying(Fall);
			}

			void FlyAway() const
			{
				constexpr int32 SceneryNear = 0x900;
				constexpr int32 FliesFor = 0x8c;
				O.SpeedY += C.S.Gravity;
				O.Y += O.SpeedY;
				O.SpeedY = std::min(O.SpeedY, -Pixel);
				O.Y = std::max(O.Y, 0);
				if ((++Patience() & 3) == 0)
				{
					if (const int32 Broken = FindObject(C, O.X, O.Y, SceneryNear, Thing::ShotScenery, 1); Broken > 0)
					{
						C.Object(Broken).State = ObjectState::Defeated;
					}
					if (Patience() > FliesFor)
					{
						O.State = BossState::IsOver;
						O.Counter = 0;
					}
				}
				ShowFlying(FlyUp);
			}

			/** Her voice pushes everybody away. */
			void ScreamOut() const
			{
				constexpr int32 HardDifficulty = 2;
				constexpr int32 ScreamSound = 0x170;
				Change(Scream);
				if (++O.Counter > 5)
				{
					++O.AnimationStep;
					if (O.AnimationStep == 1)
					{
						C.PlaySoundAt(O, ScreamSound, 0x80);
					}
					O.Counter = 0;
					if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.AnimationStep = 0;
						ReturnToStand(0x46);
					}
				}
				for (FPlayer& P : C.S.Players)
				{
					if (P.bPlays)
					{
						P.PushX = O.State != Screams ? 0 : C.World.Difficulty == HardDifficulty ? -2 * Pixel : -Pixel;
					}
				}
				ShowNow();
			}

			void DropBrick() const
			{
				constexpr int32 SeesWithin = 0x10000;
				constexpr int32 Above = 160 * Pixel;
				constexpr int32 StampStep = 6;
				if (O.Animation != C.AnimationOf(AnimationSet::Queen, CallBrick))
				{
					ChangeTo(C, O, AnimationSet::Queen, CallBrick);
					O.Counter = 0;
				}
				if ((++O.Counter & 7) == 0)
				{
					if (!C.Animate(O))
					{
						if (O.AnimationStep == StampStep)
						{
							C.PlaySoundAt(O, 0x80);
						}
					}
					else
					{
						if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
						{
							if (const int32 Added = AddObject(C, C.Player(Seen).X, O.HomeY - Above, Thing::LandingPiece, Index); Added > 0)
							{
								FObject& Fallen = C.Object(Added);
								Fallen.Animation = C.AnimationOf(AnimationSet::Queen, Brick);
								Fallen.Class = ObjectClass::Enemy;
								Fallen.SpeedY = 0;
								Fallen.State = ObjectState::Settles;
								C.PlaySoundAt(O, 0x70, 0, 0x8235);
							}
							for (FPlayer& P : C.S.Players)
							{
								if (P.bPlays)
								{
									P.Shaking = 0x23;
								}
							}
						}
						O.Counter = 0;
						ReturnToStand(0xd2);
					}
				}
				ShowNow();
			}
		};
	}

	void StepQueenBoss(FStepContext& C, int32 Index)
	{
		constexpr int32 KeepsAway = 40 * Pixel;
		const FQueen It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		O.Health = C.World.Templates[O.Number].Health;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.Counter = 0;
			It.ReturnToStand(0x8c);
			It.Wait();
			break;
		case FQueen::Stands:
			It.Wait();
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case FQueen::StepsBack:
			It.Step();
			break;
		case FQueen::FliesUp:
			It.FlyAway();
			break;
		case BossState::IsOver:
			StepLastWords(C, O);
			break;
		case FQueen::IsFalling:
			It.FallDown();
			break;
		case FQueen::Totters:
			It.LoseBalance();
			break;
		case FQueen::Screams:
			It.ScreamOut();
			break;
		case FQueen::DropsBrick:
			It.DropBrick();
			break;
		default:
			break;
		}
		if (O.State != BossState::IsOver)
		{
			for (FPlayer& P : C.S.Players)
			{
				if (P.bPlays)
				{
					P.X = std::min(P.X, O.X - KeepsAway);
				}
			}
		}
	}
}
