#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		/** Throws bananas; one kind walks about, the other stays where it is. */
		struct FMonkey
		{
			// Its animations.
			static constexpr int32 Banana = 0;
			static constexpr int32 Peel = 1;
			static constexpr int32 Stands = 2;
			static constexpr int32 Stoops = 3;
			static constexpr int32 Rises = 4;
			static constexpr int32 Throws = 5;
			static constexpr int32 Walks = 6;

			static constexpr uint8 PicksUp = 0x1d;
			static constexpr int32 SeesWithin = 0x10000;

			FStepContext& C;
			int32 Index;
			FObject& O;

			/** What it does while it rests: 0 rises, 1 stoops, 2 stands. */
			int32& Rest() const { return O.Own[2]; }
			bool Stays() const { return O.Own[5] != 0; }
			int32& Pause() const { return O.Own[6]; }
			int32& Target() const { return O.Own[7]; }
			void Change(int32 Number) const { ChangeTo(C, O, AnimationSet::Monkey, Number); }

			void AimAt(int32 Player) const
			{
				O.State = PicksUp;
				Target() = C.Player(Player).X;
				Change(Rises);
				O.Counter = 0;
			}

			void Walk() const
			{
				constexpr int32 RestsAfter = 0x118;
				++O.Counter;
				O.SpeedX = Lumbering(O, 7, Pixel);
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				const EWay Way = FindWay(C, O);
				if (Way == EWay::HemmedIn)
				{
					O.State = ObjectState::HemmedIn;
				}
				else if (Way == EWay::Ends)
				{
					O.SpeedX = -O.SpeedX;
					O.X += O.SpeedX;
				}
				O.Direction = O.SpeedX < 0 ? -1 : 1;
				if ((O.Counter & 7) == 0)
				{
					C.Animate(O);
				}
				C.ShowStep(O);
				C.Show(Index);
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					LookAt(O, C.Player(Seen).X);
					AimAt(Seen);
				}
				else if (O.Counter > RestsAfter)
				{
					O.State = Rests;
					Change(Rises);
					O.Counter = 0;
				}
			}

			void Throw() const
			{
				constexpr int32 ThrowsAt = 8;
				if (++O.Counter <= 4)
				{
					return;
				}
				O.Counter = 0;
				++O.AnimationStep;
				if (O.AnimationStep == ThrowsAt)
				{
					if (FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::ThrownBall, C.AnimationOf(AnimationSet::Monkey, Banana)))
					{
						Shot->State = ObjectState::Flies;
						Shot->Direction = O.Direction;
						Shot->SpeedX = (Target() - Shot->X) / 32 + O.Direction * 0x2000;
						Shot->LastAnimation = C.AnimationOf(AnimationSet::Monkey, Peel);
						Shot->LightType = 2;
					}
				}
				else if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					Change(Stands);
					O.State = Rests;
					if (!Stays())
					{
						Rest() = 1;
					}
					O.Counter = 0;
				}
			}

			void StandAbout() const
			{
				constexpr int32 StoopsAfter = 0x46;
				if (++Pause() > 5)
				{
					Pause() = 0;
					++O.AnimationStep;
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.AnimationStep = 0;
				}
				++O.Counter;
				if (!Stays())
				{
					if (O.Counter > StoopsAfter)
					{
						O.Counter = 0;
						Rest() = 1;
					}
				}
				else if (O.Counter > (3 - C.World.Difficulty) * 70)
				{
					if (const FNearest Nearest = FindPlayer(C, Index, SeesWithin); Nearest.Index >= 0)
					{
						Target() = C.Player(Nearest.Index).X;
						LookAt(O, Target());
						O.State = Chases;
						O.Own[3] = Nearest.Distance;
						O.Counter = 0;
						Change(Throws);
					}
				}
			}

			void StepRest() const
			{
				if (Rest() == 0)
				{
					O.Animation = C.AnimationOf(AnimationSet::Monkey, Rises);
					if (AnimateAfter(C, O, 4))
					{
						Rest() = 2;
						Change(Stands);
					}
				}
				else if (Rest() == 1)
				{
					O.Animation = C.AnimationOf(AnimationSet::Monkey, Stoops);
					if (AnimateAfter(C, O, 4))
					{
						if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
						{
							AimAt(Seen);
						}
						else
						{
							O.State = WalksOn;
							Change(Walks);
						}
					}
				}
				else
				{
					StandAbout();
				}
			}
		};
	}

	void StepMonkey(FStepContext& C, int32 Index)
	{
		const FMonkey It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			if (It.Stays())
			{
				O.State = Rests;
				It.Rest() = 2;
			}
			else
			{
				O.State = WalksOn;
			}
			StandOnGround(C, Index);
			return;
		case WalksOn:
			It.Walk();
			return;
		case Chases:
			It.Throw();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			return;
		case Rests:
			It.StepRest();
			break;
		case FMonkey::PicksUp:
			if (AnimateAfter(C, O, 4))
			{
				O.State = Chases;
				It.Change(FMonkey::Throws);
			}
			break;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
