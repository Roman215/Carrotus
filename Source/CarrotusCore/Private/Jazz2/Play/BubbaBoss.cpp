#include "Jazz2/Play/Bosses.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		struct FBubba
		{
			static constexpr uint8 Spits = 0x16;
			static constexpr uint8 Lands = 0x1d;
			static constexpr uint8 Whirls = 0x22;

			enum EPart : int32
			{
				Spit = 0,
				Fall = 2,
				FallFromWhirl = 3,
				Fire = 4,
				Jump = 5,
				Whirl = 6,
				BeginWhirl = 7,
				EndWhirl = 8,
			};
			enum EWhirl : int32
			{
				Begins = 0,
				GoesOn = 1,
				Ends = 2,
			};

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			int32& WhirlTime() const { return O.Own[6]; }
			int32& Phase() const { return O.Own[7]; }
			int32& GoalX() const { return O.Own[8]; }
			int32& GoalY() const { return O.Own[9]; }
			int32& WhirlSound() const { return O.Own[10]; }

			void Change(EPart Part) const { O.Animation = C.AnimationOf(AnimationSet::Bubba, Part); }
			void Restart(EPart Part) const
			{
				Change(Part);
				O.AnimationStep = 0;
				O.Counter = 0;
			}
			void ShowNow() const
			{
				C.ShowStep(O);
				C.Show(Index);
			}
			/** Every fourth step a picture, from the counter. */
			bool ShowByCounter() const
			{
				const int32 Count = C.FrameCount(O.Animation);
				O.AnimationStep = static_cast<int8>(O.Counter / 4);
				if (O.AnimationStep < Count)
				{
					return false;
				}
				O.AnimationStep = static_cast<int8>(Count - 1);
				return true;
			}

			void Choose() const
			{
				constexpr int32 SeesWithin = 200000;
				constexpr int32 SpitsWithin = 192 * Pixel;
				constexpr int32 LevelWith = 32 * Pixel;
				constexpr int32 WhirlRate = 5000;
				O.AnimationStep = 0;
				O.Counter = 0;
				O.SpeedY = 0;
				const int32 Seen = FindPlayer(C, Index, SeesWithin).Index;
				const FPlayer& P = C.Player(std::max(Seen, 0));
				const bool bLevel = P.Y - LevelWith < O.Y && O.Y < P.Y + LevelWith;
				if (Seen >= 0 && bLevel && std::abs(P.X - O.X) < SpitsWithin && IsAhead(O, P.X))
				{
					O.State = Spits;
					Change(Spit);
					Victim() = Seen;
				}
				else if (Seen < 0 || (C.Random() & 3) != 0)
				{
					O.State = Leaps;
					Change(Jump);
					O.SpeedX = O.Direction * Pixel;
				}
				else
				{
					O.State = Whirls;
					Phase() = Begins;
					Change(BeginWhirl);
					GoalX() = P.X;
					GoalY() = P.Y;
					Victim() = Seen;
					WhirlSound() = WhirlRate;
				}
				ShowNow();
			}

			void Leap() const
			{
				constexpr int32 LeavesGround = 0xb;
				++O.Counter;
				ShowByCounter();
				if (O.Counter > LeavesGround)
				{
					O.SpeedY = (O.SpeedY > -1 ? -5 * Pixel : O.SpeedY) + C.S.Gravity;
					if (O.SpeedY > -1)
					{
						O.State = ObjectState::Falls;
						Restart(Fall);
					}
					O.Y += O.SpeedY;
					O.X += O.SpeedX;
				}
				ShowNow();
			}

			void FallDown() const
			{
				constexpr int32 FirstThud = 0x37;
				++O.Counter;
				O.AnimationStep = static_cast<int8>(O.Counter / 4);
				if (O.Animation == C.AnimationOf(AnimationSet::Bubba, FallFromWhirl))
				{
					O.AnimationStep &= 3;
				}
				else
				{
					O.AnimationStep = std::min<int8>(O.AnimationStep, 3);
				}
				O.SpeedY = std::min(O.SpeedY + C.S.Gravity, 6 * Pixel);
				O.Y += O.SpeedY;
				O.X += O.SpeedX;
				O.Frame = C.FrameAt(O.Animation, 0);
				if (IsInGround(C, O))
				{
					O.Y -= 6 * Pixel;
					StandOnGround(C, Index);
					O.State = Lands;
					O.AnimationStep = 4;
					O.Counter = 0x10;
					O.SpeedY = 0;
					O.SpeedX = 0;
					C.PlaySoundAt(O, static_cast<int32>(C.Random() & 3) + FirstThud);
				}
				ShowNow();
			}

			void SpitFire() const
			{
				constexpr int32 SpitStep = 0xb;
				constexpr int32 SpitSound = 0x3b;
				constexpr int32 Flash = 3;
				if (++O.Counter > 3)
				{
					O.Counter = 0;
					++O.AnimationStep;
					if (O.AnimationStep == SpitStep)
					{
						if (FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::Shot, C.AnimationOf(AnimationSet::Bubba, Fire)))
						{
							Shot->Direction = O.Direction;
							Shot->SpeedX = (C.World.Difficulty + 3) * Pixel;
							Shot->SpeedY = 0;
							Shot->AccelerationX = 0;
							Shot->AccelerationY = 0;
							Shot->Range = 0x46;
							Shot->Damage() = 2;
							Shot->LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
							Shot->LightType = 2;
							Shot->AnimationStep = 0;
							C.ShowStep(*Shot);
							C.PlaySoundAt(O, SpitSound);
						}
					}
					else if (const int32 Count = C.FrameCount(O.Animation); O.AnimationStep >= Count)
					{
						O.State = Rests;
						O.AnimationStep = static_cast<int8>(Count - 1);
					}
				}
				ShowNow();
			}

			void Land() const
			{
				++O.Counter;
				if (ShowByCounter())
				{
					O.State = Rests;
					LookBack(O, C.Player(Victim()).X);
				}
				ShowNow();
			}

			void BeginToMove() const
			{
				const int32 X = (GoalX() - O.X) / Pixel;
				const int32 Y = (GoalY() - O.Y) / Pixel;
				Phase() = GoesOn;
				WhirlTime() = static_cast<int32>(std::sqrt(static_cast<double>(X * X + Y * Y))) / (C.World.Difficulty * 2 + 4);
				const int32 Speed = WhirlTime() > 0 ? Pixel / WhirlTime() : Pixel;
				O.SpeedX = Speed * X;
				O.SpeedY = Speed * Y;
			}

			/** A tornado to where the player was. */
			void WhirlOn() const
			{
				constexpr int32 WindSound = 0x3c;
				const bool bEnds = AnimateAfter(C, O, Phase() == Begins ? 8 : 4);
				if (bEnds)
				{
					O.AnimationStep = 0;
				}
				switch (Phase())
				{
				case Begins:
					if (bEnds)
					{
						Change(Whirl);
						BeginToMove();
					}
					break;
				case GoesOn:
					if (--WhirlTime() < 1)
					{
						Phase() = Ends;
						O.AnimationStep = 0;
						Change(EndWhirl);
					}
					O.X += O.SpeedX;
					O.Y += O.SpeedY;
					break;
				case Ends:
					O.SpeedX /= 2;
					O.X += O.SpeedX;
					O.SpeedY /= 2;
					O.Y += O.SpeedY;
					if (bEnds)
					{
						O.State = ObjectState::Falls;
						Restart(FallFromWhirl);
						Phase() = Begins;
					}
					break;
				default:
					break;
				}
				WhirlSound() += Phase() == Begins ? 50 : Phase() == Ends ? -100 : 0;
				C.HoldSound(O, WindSound, 100, WhirlSound());
				ShowNow();
			}
		};
	}

	void StepBubba(FStepContext& C, int32 Index)
	{
		const FBubba It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			return;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case Leaps:
			It.Leap();
			break;
		case BossState::IsOver:
			// Nobody can cut this short.
			StepLastWords(C, O, BossEnd::AfterCut);
			break;
		case ObjectState::Falls:
			It.FallDown();
			break;
		case FBubba::Spits:
			It.SpitFire();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case FBubba::Lands:
			It.Land();
			break;
		case FBubba::Whirls:
			It.WhirlOn();
			break;
		case BossState::Comes:
			It.Change(FBubba::Spit);
			O.Direction = 1;
			StandOnGround(C, Index);
			O.State = Rests;
			[[fallthrough]];
		case Rests:
			It.Choose();
			break;
		default:
			break;
		}
		TellStrength(C, Index);
	}
}
