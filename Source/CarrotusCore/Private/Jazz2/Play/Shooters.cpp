#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void StepHatter(FStepContext& C, int32 Index)
	{
		constexpr int32 Hat = 0;
		constexpr int32 Cup = 1;
		constexpr int32 Pours = 2;
		constexpr int32 Tea = 3;
		constexpr int32 Walks = 4;
		constexpr uint8 Throws = 7;
		constexpr uint8 HasThrown = 0x1d;
		constexpr int32 LooksAfter = 0x46;
		constexpr int32 SeesWithin = 0x4000;
		constexpr int32 Loud = 0x80;
		constexpr int32 TeaFlash = 0x50;
		FObject& O = C.Object(Index);
		int32& Victim = O.Own[2];
		int32& Again = O.Own[3];
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = WalksOn;
			break;
		case WalksOn:
			Walk(C, Index);
			O.SpeedX = Lumbering(O, 7, Pixel);
			if (++O.Counter > LooksAfter)
			{
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					O.State = Throws;
					O.Counter = 0;
					Victim = Seen;
					Again = static_cast<int32>(C.Random() & 3);
					ChangeTo(C, O, AnimationSet::Hatter, Pours);
					O.Direction = O.X <= C.Player(Seen).X ? 1 : -1;
				}
			}
			break;
		case ObjectState::Defeated:
		{
			constexpr std::array<std::array<int32, 2>, 2> Pieces{{{Hat, 0xe0}, {Cup, 0xe1}}};
			for (const auto& [Animation, Sound] : Pieces)
			{
				if (const int32 Added = AddObject(C, O.X, O.Y, Thing::Splinter, 0); Added > 0)
				{
					C.Object(Added).Animation = C.AnimationOf(AnimationSet::Hatter, Animation);
					C.Object(Added).Own[7] = Sound;
				}
			}
			Defeat(C, Index);
			break;
		}
		case Throws:
		case HasThrown:
			++O.Counter;
			O.AnimationStep = static_cast<int8>(O.Counter / 4);
			if ((O.Counter & 3) == 0)
			{
				if (O.AnimationStep == 3)
				{
					C.PlaySoundAt(O, 0xe4, Loud);
				}
				else if (O.AnimationStep == 0x13)
				{
					C.PlaySoundAt(O, 0xe3, Loud);
				}
				else if (O.AnimationStep == 0x0c && O.State == Throws)
				{
					C.PlaySoundAt(O, 0xe2, Loud);
					if (FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::Shot, C.AnimationOf(AnimationSet::Hatter, Tea)))
					{
						Shot->SpeedX = 2 * Pixel;
						Shot->AccelerationX = 0x2000;
						Shot->LightType = 2;
						Shot->LastAnimation = C.AnimationOf(AnimationSet::Ammo, TeaFlash);
					}
					O.Counter += 3;
					if (Again == 1)
					{
						O.State = HasThrown;
					}
				}
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.Counter = 0;
				O.AnimationStep = 0;
				if (--Again < 0)
				{
					O.State = WalksOn;
					ChangeTo(C, O, AnimationSet::Hatter, Walks);
				}
			}
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::Frozen:
			BreakOut(C, Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	namespace
	{
		/** It sits and smokes, and its rings make dizzy. Shot at it only coughs. */
		struct FCaterpillar
		{
			enum EPart : int32
			{
				Sits,
				LiftsPipe,
				Smokes,
				LowersHead,
				Blows,
				RaisesHead,
			};
			// Its animations.
			static constexpr int32 HeadLowers = 0;
			static constexpr int32 Blowing = 1;
			static constexpr int32 Coughs = 2;
			static constexpr int32 Sitting = 3;
			static constexpr int32 PipeRises = 4;
			static constexpr int32 Smoking = 5;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Part() const { return O.Own[1]; }
			int32& Left() const { return O.Own[2]; }
			int32 Draw(uint32 Mask, int32 Least) const { return static_cast<int32>(C.Random() & Mask) + Least; }

			void GoOn(EPart Next) const
			{
				Part() = Next;
				O.Counter = 0;
			}
			/** Shows an animation at a pace of its own and stays at its last picture; true when it is over. */
			bool PlayOnce(int32 Number, int32 StepsPerFrame) const
			{
				O.Animation = C.AnimationOf(AnimationSet::Caterpillar, Number);
				O.AnimationStep = static_cast<int8>(O.Counter / StepsPerFrame);
				if (O.AnimationStep < C.FrameCount(O.Animation))
				{
					return false;
				}
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
				return true;
			}

			void Cough() const
			{
				constexpr int32 CoughSound = 0x6f;
				constexpr int32 CoughTime = 0x15e;
				O.Health = 0x7f;
				if (O.Animation != C.AnimationOf(AnimationSet::Caterpillar, Coughs))
				{
					O.Counter = 0;
					ChangeTo(C, O, AnimationSet::Caterpillar, Coughs);
				}
				if ((++O.Counter & 7) == 7)
				{
					++O.AnimationStep;
					const int32 Rate = Draw(0x1fff, 15000);
					C.PlaySoundAt(O, CoughSound, Draw(0x1f, 0x14), Rate);
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.AnimationStep = 0;
					if (O.Counter >= CoughTime)
					{
						O.State = ObjectState::Walks;
						O.Animation = C.AnimationOf(AnimationSet::Caterpillar, Sitting);
						GoOn(Sits);
						Left() = Draw(0x7f, 0x46);
					}
				}
			}

			void Smoke() const
			{
				++O.Counter;
				switch (Part())
				{
				case Sits:
					ChangeTo(C, O, AnimationSet::Caterpillar, Sitting);
					if (O.Counter > Left())
					{
						GoOn(LiftsPipe);
					}
					break;
				case LiftsPipe:
					if (PlayOnce(PipeRises, 8))
					{
						Left() = Draw(3, 1);
						GoOn(Smokes);
					}
					break;
				case Smokes:
					if (PlayOnce(Smoking, 8) && --Left() < 1)
					{
						GoOn(LowersHead);
					}
					break;
				case LowersHead:
					if (PlayOnce(HeadLowers, 8))
					{
						Left() = Draw(7, 4);
						GoOn(Blows);
					}
					break;
				case Blows:
					if (PlayOnce(Blowing, 12) && O.Counter % 12 == 11)
					{
						O.Counter = 0;
						--Left();
						AddAtGun(C, Index, Thing::SwayingPiece);
						if (Left() < 1)
						{
							GoOn(RaisesHead);
						}
					}
					break;
				case RaisesHead:
					O.Animation = C.AnimationOf(AnimationSet::Caterpillar, HeadLowers);
					O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - O.Counter / 8 - 1);
					if (O.AnimationStep < 0)
					{
						O.AnimationStep = 0;
						Left() = Draw(0x1f, 0);
						GoOn(Sits);
					}
					break;
				default:
					break;
				}
			}
		};
	}

	void StepCaterpillar(FStepContext& C, int32 Index)
	{
		constexpr uint8 IsHit = 0x0e;
		const FCaterpillar It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Walks;
			O.Counter = 0;
			O.Direction = -1;
			It.Left() = It.Draw(0x1f, 0);
			return;
		case ObjectState::Walks:
			It.Smoke();
			break;
		case ObjectState::Frozen:
			O.Frozen = 0;
			[[fallthrough]];
		case IsHit:
			It.Cough();
			break;
		default:
			if (O.State != ObjectState::HemmedIn)
			{
				StepAsUsual(C, Index);
			}
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	void StepDragon(FStepContext& C, int32 Index)
	{
		constexpr int32 Spits = 0;
		constexpr int32 Sits = 1;
		constexpr int32 TurnsRound = 2;
		constexpr int32 Fire = 0x37;
		constexpr int32 TurnsAfter = 0x118;
		constexpr int32 TurnsAfterFire = 0xd2;
		constexpr int32 LooksBelow = 0x8c;
		constexpr int32 SeesWithin = 0x10000;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			PutOnGround(C, Index);
			O.State = Waits;
			O.Counter = TurnsAfter;
			O.Direction = 1;
			O.Animation = C.AnimationOf(AnimationSet::Dragon, Sits);
			return;
		case Waits:
			if (O.Counter < 1)
			{
				O.Counter = 0;
				O.State = Turns;
				ChangeTo(C, O, AnimationSet::Dragon, TurnsRound);
				C.ShowStep(O);
			}
			else
			{
				--O.Counter;
				AnimateSlowly(C, O);
				if (O.Counter < LooksBelow)
				{
					if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
					{
						// Somebody behind it makes it turn round with the next step.
						if (IsAhead(O, C.Player(Seen).X))
						{
							O.State = Chases;
						}
						O.Counter = 0;
						ChangeTo(C, O, AnimationSet::Dragon, Spits);
					}
				}
			}
			C.Show(Index);
			return;
		case Chases:
			if ((++O.Counter & 3) == 0 && C.Animate(O))
			{
				O.State = Waits;
				O.Counter = TurnsAfterFire;
				O.Animation = C.AnimationOf(AnimationSet::Dragon, Sits);
			}
			if (O.Counter > 0x18 && O.Counter < 0x28 && O.Counter % 3 == 0)
			{
				if (FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::Flame, C.AnimationOf(AnimationSet::Ammo, Fire)))
				{
					Shot->SpeedX = 2 * Pixel;
					Shot->AccelerationX = 0x2000;
					Shot->ShotTraits() = ShotTrait::Burns;
					Shot->LightType = 1;
				}
			}
			C.ShowStep(O);
			C.Show(Index);
			return;
		case ObjectState::Frozen:
			O.Own[5] = 0;
			BreakOut(C, Index);
			return;
		case Turns:
			if (AnimateAfter(C, O, 3))
			{
				O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
				C.ShowStep(O);
				C.Show(Index);
				O.State = Waits;
				O.Direction = static_cast<int8>(-O.Direction);
				O.Animation = C.AnimationOf(AnimationSet::Dragon, Sits);
				O.Counter = TurnsAfter;
				return;
			}
			C.ShowStep(O);
			C.Show(Index);
			return;
		default:
			if (O.State != ObjectState::HemmedIn)
			{
				StepAsUsual(C, Index);
			}
			return;
		}
	}
}
