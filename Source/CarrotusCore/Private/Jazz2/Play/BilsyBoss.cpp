#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		namespace Part
		{
			constexpr int32 Snaps = 0;
			constexpr int32 Appears = 1;
			constexpr int32 Vanishes = 2;
			constexpr int32 Ball = 3;
			constexpr int32 Stands = 4;
		}

		void AddSparkle(FStepContext& C, const FObject& O)
		{
			constexpr int32 Sparkle = 0x56;
			if (const int32 Added = AddObject(C, O.X, O.Y, Thing::LandingPiece, 0); Added > 0)
			{
				C.Object(Added).Animation = C.AnimationOf(AnimationSet::Pickups, Sparkle);
				C.Object(Added).Light = 1;
				C.Object(Added).LightType = 2;
			}
		}
	}

	/** Bilsy's ball follows a player; the sharper it has to turn, the slower it flies. */
	void StepBollyMissile(FStepContext& C, int32 Index)
	{
		constexpr int32 FliesFor = 0x8d;
		constexpr int32 LeastSpeed = 8;
		constexpr int32 OwnSize = 0x40;
		FObject& O = C.Object(Index);
		int32& Angle = O.Own[2];
		int32& AngleBefore = O.Own[3];
		const int32 Victim = O.Own[4];
		int32& Age = O.Own[5];
		int32& Speed = O.Own[6];
		if (O.State == ObjectState::Bursts)
		{
			O.Frozen = 0;
			Vanish(C, Index);
			return;
		}
		if (O.State != ObjectState::Starts && O.State != ObjectState::Flies)
		{
			DeleteObject(C, Index);
			return;
		}
		if (O.State == ObjectState::Starts)
		{
			Age = 0;
			AngleBefore = Angle;
			Speed = 0x10;
			O.State = ObjectState::Flies;
		}
		const FPlayer& P = C.Player(Victim);
		Angle = AngleOf(P.X - O.X, P.Y - O.Y) & 0x3ff;
		int32 Turn = Angle - AngleBefore;
		if (Turn < -0x200)
		{
			Turn += 0x400;
		}
		AngleBefore = Angle;
		Speed = std::max(((0x400 - std::abs(Turn)) / 32 + Speed) / 2, LeastSpeed);
		O.SpeedX = Cosine(Angle) * Speed / 8;
		O.SpeedY = Sine(Angle) * Speed / 8;
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		if (++Age >= FliesFor)
		{
			const int32 Count = static_cast<int32>(C.Random() & 3) + 4;
			for (int32 Each = 0; Each < Count; ++Each)
			{
				AddSparkle(C, O);
			}
			O.State = ObjectState::Bursts;
			return;
		}
		if (++O.Counter > 3)
		{
			O.Counter = 0;
			C.Animate(O);
			if ((C.Random() & 1) != 0)
			{
				AddSparkle(C, O);
			}
		}
		if (O.X >= C.World.RightEnd())
		{
			O.AnimationStep = 0;
			O.Counter = 0;
			O.LightType = 0;
			O.State = ObjectState::Bursts;
		}
		C.ShowStep(O);
		C.ShowTurned(Index, O.X, O.Y, 3, -Angle >> 2 & 0xff, OwnSize, O.Frame, 0);
	}

	namespace
	{
		/** He appears here and there on his stage and snaps his fingers. */
		struct FBilsy
		{
			static constexpr uint8 Snaps = 0x16;
			static constexpr uint8 Appears = 0x18;
			static constexpr uint8 Vanishes = 0x19;
			static constexpr uint8 Stands = 0x1c;

			struct FVoice
			{
				int32 Appears;
				int32 Vanishes;
				int32 VanishesAnew;
				int32 Claps;
				int32 Snaps;
				int32 Throws;
			};
			static constexpr FVoice Usual{0x2b, 0x31, 0x2b, 0x2c, 0x2e, 0x2b};
			static constexpr FVoice Xmas{0x1e6, 0x1ec, 0x1ec, 0x1e7, 0x1e9, 0x1e8};

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			int32& StageX() const { return O.Own[8]; }
			int32& StageY() const { return O.Own[9]; }
			bool IsXmas() const { return O.Number == Thing::XmasBilsy; }
			const FVoice& Voice() const { return IsXmas() ? Xmas : Usual; }
			int32 AnyRate() const { return static_cast<int32>(C.Random() & 0xf) * 100 + 10325; }

			void Change(int32 Part) const { O.Animation = C.AnimationOf(O.SecondAnimation, Part); }
			void ShowNow() const
			{
				C.ShowStep(O);
				C.Show(Index);
			}

			void Come() const
			{
				constexpr int32 ComesAfter = 0x46;
				if (++O.Counter <= ComesAfter)
				{
					return;
				}
				Change(Part::Stands);
				StandOnGround(C, Index);
				StageX() = O.X;
				StageY() = O.Y;
				O.Direction = -1;
				Change(Part::Appears);
				O.State = Appears;
				O.AnimationStep = 0;
				O.Counter = 0;
				C.PlaySoundAt(O, Voice().Appears, 0x80);
			}

			void Appear() const
			{
				if (AnimateAfter(C, O, 2))
				{
					O.State = Stands;
					Change(Part::Stands);
					O.AnimationStep = 0;
					const int32 X = C.Player(Victim()).X;
					if (X < O.X - Pixel || X > O.X + Pixel)
					{
						O.Direction = X < O.X ? -1 : 1;
					}
				}
				ShowNow();
			}

			void Stand() const
			{
				constexpr int32 LooksAfter = 0x1f;
				constexpr int32 SeesWithin = 0x20000;
				constexpr int32 ClapsAt = 0x10;
				if (++O.Counter > LooksAfter)
				{
					if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
					{
						Victim() = Seen;
						O.Counter = 0;
						if (IsAhead(O, C.Player(Seen).X))
						{
							O.State = Snaps;
							Change(Part::Snaps);
							C.PlaySoundAt(O, Voice().Snaps, 0x80);
						}
						else
						{
							O.State = Vanishes;
							Change(Part::Vanishes);
							C.PlaySoundAt(O, Voice().Vanishes, 0x40, 4000);
						}
					}
				}
				if (O.Counter == ClapsAt)
				{
					C.PlaySoundAt(O, Voice().Claps, 0x1c, 22000);
				}
				ShowAtTime(C, O, O.Counter / 5);
				C.Show(Index);
			}

			void Throw() const
			{
				constexpr int32 Flash = 3;
				FObject* const Ball = AddEnemyShot(C, Index, EBehaviour::BollyMissile, C.AnimationOf(O.SecondAnimation, Part::Ball));
				if (Ball == nullptr)
				{
					return;
				}
				Ball->Direction = O.Direction;
				Ball->Own[5] = 0x100;
				Ball->Damage() = 2;
				Ball->LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
				Ball->LightType = 2;
				Ball->AnimationStep = 0;
				C.ShowStep(*Ball);
				Ball->Own[2] = O.Direction * 0x200 - 0x80;
				Ball->Own[4] = Victim();
				C.PlaySoundAt(O, Voice().Throws, IsXmas() ? 0x80 : 0x40, IsXmas() ? 0 : AnyRate());
			}

			void Snap() const
			{
				constexpr int32 ThrowStep = 0xe;
				constexpr int32 XmasRate = 6300;
				if (++O.Counter > 2)
				{
					O.Counter = 0;
					++O.AnimationStep;
					if (O.AnimationStep == ThrowStep)
					{
						Throw();
					}
					else if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						O.State = Vanishes;
						O.AnimationStep = 0;
						Change(Part::Vanishes);
						const int32 Rate = AnyRate();
						C.PlaySoundAt(O, Voice().VanishesAnew, 0x40, IsXmas() ? Rate - 10325 + XmasRate : Rate);
					}
				}
				ShowNow();
			}

			void Vanish() const
			{
				if (AnimateAfter(C, O, 2))
				{
					O.State = Appears;
					O.X = (static_cast<int32>(C.Random() & 0x1f) - 0xf) * 10 * Pixel + StageX();
					O.Y = StageY();
					O.AnimationStep = 0;
					Change(Part::Appears);
					O.Direction = C.Player(Victim()).X < O.X ? -1 : 1;
					C.PlaySoundAt(O, Voice().Appears, 0x40, AnyRate());
				}
				ShowNow();
			}

			/** Fire comes out of the ice around him, and it melts twice as fast. */
			void Melt() const
			{
				constexpr int32 FireAnimation = 0x0d;
				constexpr int32 Below = 40 * Pixel;
				if ((C.Random() & 1) != 0)
				{
					const int32 X = (static_cast<int32>(C.Random() & 0x3f) - 0x1f) * Pixel + O.X;
					if (const int32 Added = AddObject(C, X, O.Y + Below, Thing::Bare, 0); Added > 0)
					{
						FObject& Fire = C.Object(Added);
						Fire.Behaviour = EBehaviour::BurningFlame;
						Fire.Counter = 0;
						Fire.Animation = C.AnimationOf(AnimationSet::Ammo, FireAnimation);
						Fire.AnimationStep = 0;
						Fire.Traits = ObjectTrait::Untouched;
						Fire.LightType = 1;
						Fire.Class = ObjectClass::Target;
						Fire.Number = Thing::PoweredFlame;
					}
				}
				const uint8 Left = static_cast<uint8>(O.Frozen < 2 ? 0 : O.Frozen - 2);
				if (O.Frozen < 2)
				{
					O.State = O.StateBefore;
				}
				O.Frozen = (C.S.Steps & 7) < 3 ? uint8{0} : Left;
				C.Show(Index);
				O.Frozen = Left;
			}
		};
	}

	void StepBilsyBoss(FStepContext& C, int32 Index)
	{
		const FBilsy It{C, Index, C.Object(Index)};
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
			return;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			return;
		case BossState::IsOver:
			StepLastWords(C, O, BossEnd::CanBeCutSoon);
			break;
		case FBilsy::Snaps:
			It.Snap();
			break;
		case ObjectState::Frozen:
			It.Melt();
			break;
		case FBilsy::Appears:
			It.Appear();
			break;
		case FBilsy::Vanishes:
			It.Vanish();
			break;
		case FBilsy::Stands:
			It.Stand();
			break;
		case BossState::Comes:
			It.Come();
			break;
		default:
			break;
		}
		TellStrength(C, Index);
	}
}
