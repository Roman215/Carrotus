#include "Jazz2/Play/Bosses.h"

#include <cmath>

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		/** It flies from mark to mark, each of which it uses up. */
		struct FRocketTurtle
		{
			enum EPart : int32
			{
				Falls = 0,
				Climbs = 1,
				Turns = 3,
			};

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& GoalX() const { return O.Own[6]; }
			int32& GoalY() const { return O.Own[7]; }

			void ChooseGoal() const
			{
				constexpr int32 Mark = 0xf2;
				const int32 TileX = TileOf(O.X);
				const int32 TileY = TileOf(O.Y);
				int32 Farthest = 0;
				for (int32 Y = -2; Y < 4; ++Y)
				{
					for (int32 X = -4; X < 6; ++X)
					{
						const bool bInLevel = TileX + X >= 0 && TileX + X < C.World.TileColumns() && TileY + Y >= 0 && TileY + Y < C.World.TileRows();
						if (!bInLevel || C.EventAt(TileX + X, TileY + Y) != Mark)
						{
							continue;
						}
						C.SetEvent(TileX + X, TileY + Y, 0);
						if (X * X + Y * Y > Farthest)
						{
							Farthest = X * X + Y * Y;
							GoalX() = (TileX + X) * TileUnits;
							GoalY() = (TileY + Y) * TileUnits;
						}
					}
				}
			}

			void Fly() const
			{
				constexpr int32 FarAway = 0x800;
				if ((O.Counter & 0xf) == 0)
				{
					ChooseGoal();
				}
				int32 X = GoalX() - O.X;
				int32 Y = GoalY() - O.Y;
				const int32 Square = Wrapped(int64{X / (2 * Pixel)} * (X / (2 * Pixel)) + int64{Y / (2 * Pixel)} * (Y / (2 * Pixel)));
				const int32 Distance = Square < FarAway ? static_cast<int32>(std::sqrt(static_cast<double>(std::max(Square, 0)))) : 0x40;
				if (Distance > 1)
				{
					const int32 Force = (C.World.Difficulty + 3) * 0x100 / Distance;
					X = Wrapped(int64{X} * Force) / 32;
					Y = Wrapped(int64{Y} * Force) / 32;
				}
				O.SpeedX = Wrapped(int64{O.SpeedX} + X) / 16;
				O.SpeedY = Wrapped(int64{O.SpeedY} + Y) / 16;
				LookAlong(O);
				O.X += O.SpeedX;
				O.Y += O.SpeedY;
				++O.Counter;
				Animate(Y);
				C.ShowStep(O);
				C.Show(Index);
			}

			/** On the way up it leans back, on the way down forward, with the turn between them. */
			void Animate(int32 Way) const
			{
				const auto Shows = [this](int32 Part) { return O.Animation == C.AnimationOf(AnimationSet::RocketTurtle, Part); };
				if (Way < 1)
				{
					if (Shows(Falls))
					{
						O.Animation = C.AnimationOf(AnimationSet::RocketTurtle, Turns);
						O.AnimationStep = static_cast<int8>(C.FrameCount(O.Animation) - 1);
					}
				}
				else if (Shows(Climbs))
				{
					ChangeTo(C, O, AnimationSet::RocketTurtle, Turns);
				}
				if (!Shows(Turns))
				{
					O.AnimationStep = static_cast<int8>(O.AnimationStep + ((O.Counter & 3) == 0 ? 1 : 0));
				}
				else if ((O.Counter & 1) != 0)
				{
					O.AnimationStep = static_cast<int8>(O.AnimationStep + (Way < 1 ? -1 : 1));
					if (O.AnimationStep < 0 || O.AnimationStep >= C.FrameCount(O.Animation))
					{
						ChangeTo(C, O, AnimationSet::RocketTurtle, Way < 1 ? Climbs : Falls);
					}
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.AnimationStep = 0;
				}
			}
		};
	}

	void StepRocketTurtle(FStepContext& C, int32 Index)
	{
		constexpr int32 LooksFor = 0x118;
		const FRocketTurtle It{C, Index, C.Object(Index)};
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
			O.State = ObjectState::Flies;
			It.Fly();
			break;
		case ObjectState::Flies:
			It.Fly();
			break;
		case BossState::IsOver:
			StepLastWords(C, O);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case BossState::Comes:
			O.Direction = 1;
			O.State = Rests;
			[[fallthrough]];
		case Rests:
			if (++O.Counter > LooksFor)
			{
				O.State = ObjectState::Flies;
			}
			if ((O.Counter & 3) == 0)
			{
				++O.AnimationStep;
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.AnimationStep = 0;
			}
			C.ShowStep(O);
			C.Show(Index);
			break;
		default:
			break;
		}
		TellStrength(C, Index);
	}

	namespace
	{
		namespace TufPart
		{
			constexpr int32 Throws = 0;
			constexpr int32 Roars = 1;
			constexpr int32 Flame = 3;
			constexpr int32 Waits = 4;
			constexpr int32 Walks = 5;
		}
	}

	/** What Tuf throws swings out to where the player stood and comes back to him. */
	void StepTufFlame(FStepContext& C, int32 Index)
	{
		constexpr int32 HissSound = 0x1ca;
		constexpr int32 Flash = 4;
		constexpr int32 ComesBack = 0x80;
		constexpr int32 IsBack = 0x89;
		FObject& O = C.Object(Index);
		int32& Way = O.Own[2];
		C.HoldSound(O, HissSound, 0x80);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.Damage() = 1;
			O.Class = ObjectClass::EnemyShot;
			O.Animation = C.AnimationOf(AnimationSet::TufBoss, TufPart::Flame);
			O.LightType = 2;
			O.LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
			O.State = ObjectState::Flies;
			break;
		case ObjectState::Flies:
		case ObjectState::Bursts:
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			return;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			return;
		default:
			return;
		}
		Way += C.World.Difficulty + 1;
		if (Way < ComesBack)
		{
			O.X = Sine(Way * 4) * O.SpeedX + O.HomeX;
			O.Y = Sine(Way * 4) * O.SpeedY + O.HomeY;
		}
		else
		{
			const FObject& Tuf = C.Object(O.Maker);
			O.X = (Tuf.Direction * 16 * Pixel + Tuf.X + O.X) / 2;
			O.Y = (Tuf.Y + O.Y) / 2;
			if (Way > IsBack)
			{
				DeleteObject(C, Index);
			}
		}
		if (AnimateAfter(C, O, 2))
		{
			O.AnimationStep = 0;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	namespace
	{
		struct FTuf
		{
			static constexpr uint8 Throws = 0x16;
			static constexpr uint8 Roars = 0x1d;
			static constexpr uint8 WaitsForFlame = 0x1f;
			static constexpr int32 SeesWithin = 0x40000;

			FStepContext& C;
			int32 Index;
			FObject& O;

			/** Steps until the flame is back. */
			int32& FlameTime() const { return O.Own[2]; }
			int32& AimX() const { return O.Own[3]; }
			int32& AimY() const { return O.Own[4]; }
			int32& Victim() const { return O.Own[10]; }

			void WalkOn() const
			{
				constexpr int32 TurnSound = 0xac;
				constexpr int32 StepSound = 0x80;
				constexpr int32 LooksAfter = 0x46;
				const auto Softly = [this] { return static_cast<int32>(C.Random() & 0x1f) + 0x1f; };
				const int8 Direction = O.Direction;
				O.SpeedY = 0;
				O.SpeedX = O.Direction * 0x18000;
				Walk(C, Index);
				if ((O.Counter & 7) == 0)
				{
					if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
					{
						LookAt(O, C.Player(Seen).X);
					}
				}
				if (O.Direction != Direction)
				{
					C.PlaySoundAt(O, TurnSound, Softly());
				}
				if ((C.S.Steps & 7) == 0)
				{
					if (O.AnimationStep == 5)
					{
						C.PlaySoundAt(O, OneSoundOf(C, std::array{0x64, 0x65, 0x66, 0x67}));
					}
					else if (O.AnimationStep == 4 || O.AnimationStep == 9)
					{
						C.PlaySoundAt(O, StepSound, Softly());
					}
				}
				if (++O.Counter > LooksAfter && (O.Counter & 3) == 0)
				{
					const int32 Seen = FindPlayer(C, Index, SeesWithin).Index;
					if (Seen >= 0 && IsAhead(O, C.Player(Seen).X))
					{
						O.State = Throws;
						ChangeTo(C, O, AnimationSet::TufBoss, TufPart::Throws);
						O.Counter = 0;
						Victim() = Seen;
					}
				}
			}

			void Throw() const
			{
				constexpr int32 ThrowStep = 0xf;
				constexpr int32 ThrowSound = 0x1c9;
				++FlameTime();
				if (++O.Counter > 4)
				{
					const FPlayer& P = C.Player(Victim());
					++O.AnimationStep;
					O.Counter = 0;
					if (P.X < O.X - 16 * Pixel || P.X > O.X + 16 * Pixel)
					{
						O.Direction = P.X < O.X ? -1 : 1;
					}
					if (O.AnimationStep == C.World.Difficulty * 4 + 4)
					{
						AimX() = P.X;
						AimY() = P.Y;
					}
					if (O.AnimationStep == ThrowStep)
					{
						O.Animation = C.AnimationOf(AnimationSet::TufBoss, TufPart::Throws);
						if (const int32 Added = AddAtGun(C, Index, Thing::Bare); Added > 0)
						{
							FObject& Flame = C.Object(Added);
							Flame.Behaviour = EBehaviour::TufFlame;
							Flame.Damage() = 1;
							Flame.Direction = O.Direction;
							Flame.Class = ObjectClass::EnemyShot;
							Flame.SpeedX = (AimX() - Flame.X) / Pixel;
							Flame.SpeedY = (AimY() - Flame.Y) / Pixel;
							Flame.Range = 0x46;
							FlameTime() = 0;
							C.PlaySoundAt(O, ThrowSound, 0x80);
						}
					}
					else if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.AnimationStep = 0;
						if (O.Animation == C.AnimationOf(AnimationSet::TufBoss, TufPart::Throws))
						{
							O.State = WaitsForFlame;
							O.Animation = C.AnimationOf(AnimationSet::TufBoss, TufPart::Waits);
						}
					}
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void WaitForFlame() const
			{
				FlameTime() += C.World.Difficulty + 1;
				if (FlameTime() > 0x7f)
				{
					FlameTime() = 0;
					O.Counter = 0;
					O.State = Roars;
					O.Animation = C.AnimationOf(AnimationSet::TufBoss, TufPart::Roars);
				}
				if (AnimateAfter(C, O, 6))
				{
					O.AnimationStep = 0;
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void Roar() const
			{
				constexpr int32 CatchSound = 0x1c8;
				if (AnimateAfter(C, O, 3))
				{
					ChangeTo(C, O, AnimationSet::TufBoss, TufPart::Walks);
					O.State = WalksOn;
				}
				else if (O.Counter == 0 && O.AnimationStep == 3)
				{
					C.PlaySoundAt(O, CatchSound, 0x80);
				}
				C.ShowStep(O);
				C.Show(Index);
			}
		};
	}

	void StepTufBoss(FStepContext& C, int32 Index)
	{
		const FTuf It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			O.SpeedX = (C.World.Difficulty + 2) * Pixel;
			return;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case BossState::IsOver:
			// His last words are told one step later and the time runs from there.
			if (++O.Counter < 2)
			{
				TellAll(C, HomeParameter(C, O, 0), LastWordsTime);
			}
			StepBossEnd(C, O);
			break;
		case FTuf::Throws:
			It.Throw();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case FTuf::Roars:
			It.Roar();
			break;
		case FTuf::WaitsForFlame:
			It.WaitForFlame();
			break;
		case BossState::Comes:
			StandOnGround(C, Index);
			O.State = WalksOn;
			[[fallthrough]];
		case WalksOn:
			It.WalkOn();
			break;
		default:
			break;
		}
		TellStrength(C, Index);
	}

	/** Never finished: it is called and does nothing. */
	void StepTweedleBoss(FStepContext& C, int32 Index)
	{
		FObject& O = C.Object(Index);
		if (O.State == ObjectState::Starts)
		{
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
		}
		else if (O.State == ObjectState::Frozen)
		{
			Thaw(O);
			C.Show(Index);
		}
		else if (O.State != ObjectState::HemmedIn)
		{
			StepAsUsual(C, Index);
		}
	}
}
