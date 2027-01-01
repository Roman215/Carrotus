#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	namespace
	{
		constexpr int32 OwnSize = 0x40;

		namespace Part
		{
			constexpr int32 Opens = 0;
			constexpr int32 Tumbles = 1;
			constexpr int32 Open = 2;
			constexpr int32 Shut = 3;
			constexpr int32 GetsUp = 4;
			constexpr int32 Shuts = 5;
			constexpr int32 Ball = 6;
			constexpr int32 Walks = 7;
		}

		constexpr uint8 BallFalls = 0x0e;
		constexpr uint8 IsBare = 0x1d;
	}

	void StepCrab(FStepContext& C, int32 Index)
	{
		constexpr uint8 GetsUp = 0x1d;
		constexpr int32 FastestFall = 5 * Pixel;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = WalksOn;
			ChangeTo(C, O, AnimationSet::Uterus, Part::Walks);
			C.ShowStep(O);
			StandOnGround(C, Index);
			break;
		case WalksOn:
			O.SpeedX = O.Direction * Pixel;
			O.SpeedY = 0;
			Walk(C, Index);
			if ((C.S.Steps & 7) == 0)
			{
				if ((O.AnimationStep & 3) == 1)
				{
					C.PlaySoundAt(O, OneSoundOf(C, std::array{0x1d8, 0x1d9, 0x1da, 0x1db}));
				}
				else if ((O.AnimationStep & 3) == 3)
				{
					C.PlaySoundAt(O, OneSoundOf(C, std::array{0x1e2, 0x1e1}), 0x1e);
				}
			}
			break;
		case ObjectState::Falls:
			O.Animation = C.AnimationOf(AnimationSet::Uterus, Part::Tumbles);
			O.SpeedY = std::min(O.SpeedY + GravityAt(C, O.Y), FastestFall);
			O.SpeedX = O.SpeedX * 0x1f / 32;
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			if (C.TestPoint(O.X, O.Y + FeetOf(C, O)) != 0)
			{
				O.State = GetsUp;
				O.SpeedX = 0;
				O.SpeedY = 0;
				O.AccelerationX = 0;
				O.AccelerationY = 0;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Uterus, Part::GetsUp);
				C.PlaySoundAt(O, OneSoundOf(C, std::array{0x73, 0x75, 0x78, 0x7f}));
			}
			ShowAtTime(C, O, C.S.Steps >> 3);
			C.Show(Index);
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case GetsUp:
			if (AnimateAfter(C, O, 6))
			{
				O.State = WalksOn;
				ChangeTo(C, O, AnimationSet::Uterus, Part::Walks);
			}
			C.ShowStep(O);
			C.Show(Index);
			break;
		case ObjectState::HemmedIn:
			MarchInPlace(C, Index);
			break;
		default:
			StepAsUsual(C, Index);
			break;
		}
	}

	void StepUterusBall(FStepContext& C, int32 Index)
	{
		constexpr uint8 ReturnsToRing = 0x1d;
		constexpr int32 WayBack = 0x40;
		FObject& O = C.Object(Index);
		FObject Nobody;
		FObject& Boss = O.Maker > 0 && O.Maker < C.ObjectLimit() ? C.Object(O.Maker) : Nobody;
		int32& Place = O.Own[2];
		int32& Angle = O.Own[3];
		const auto InRing = [&](int32 Turn) { return Sine(Boss.Own[2] + Turn + Place) * 0x40; };
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = ObjectState::Flies;
			O.Animation = C.AnimationOf(AnimationSet::Uterus, Part::Ball);
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			break;
		case ObjectState::Flies:
			O.X = InRing(0) + Boss.X;
			O.Y = InRing(0x100) + Boss.Y;
			Angle = (Place + Boss.Own[2] * 2) / 4;
			break;
		case BallFalls:
			if (C.TestPoint(O.X, O.Y + 8 * Pixel) == 0)
			{
				O.SpeedY += GravityAt(C, O.Y);
				O.Y += O.SpeedY;
			}
			else
			{
				O.Y -= O.SpeedY;
				O.SpeedY = -(O.SpeedY / 2);
			}
			Angle = 0;
			if (--O.Counter < 1)
			{
				O.Counter = 0;
				O.State = ReturnsToRing;
				O.Own[4] = (InRing(0x100) + Boss.X - O.X) / WayBack;
				O.Own[5] = (InRing(-0x200) + Boss.Y - O.Y) / WayBack;
			}
			break;
		case ObjectState::Frozen:
			Thaw(O);
			break;
		case ReturnsToRing:
			++O.Counter;
			O.X += O.Own[4];
			O.Y += O.Own[5];
			if (O.Counter > WayBack)
			{
				O.State = ObjectState::Flies;
			}
			break;
		default:
			break;
		}
		++Boss.Own[3];
		C.ShowTurned(Index, O.X, O.Y, 3, Angle, OwnSize, C.FrameAt(O.Animation, 0), 0);
	}

	namespace
	{
		struct FUterus
		{
			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Turn() const { return O.Own[2]; }
			/** Its balls count themselves in every step. */
			int32& Balls() const { return O.Own[3]; }
			int32& Tilt() const { return O.Own[4]; }
			int32& Haste() const { return O.Own[5]; }
			int32& Victim() const { return O.Own[6]; }
			int32& LastWords() const { return O.Own[7]; }
			int32& Clock() const { return O.Own[9]; }

			void Appear() const
			{
				O.State = ObjectState::Flies;
				O.Direction = -1;
				const int32 Count = C.World.Difficulty * 2 + 4;
				for (int32 Ball = 0; Ball < Count; ++Ball)
				{
					if (const int32 Added = AddObject(C, O.X, O.Y, Thing::UterusBall, Index); Added > 0)
					{
						C.Object(Added).Own[2] = 0x400 / Count * Ball;
					}
				}
				Haste() = 2;
				LastWords() = HomeParameter(C, O, 0);
				Victim() = -1;
			}

			/** False while the ruin flickers. */
			bool FallDown() const
			{
				constexpr int32 LastCry = 0x1e0;
				constexpr int32 BurnsUntil = 0x1ea;
				if (O.Counter == 0)
				{
					C.PlaySoundAt(O, LastCry);
					TellAll(C, LastWords(), LastWordsTime);
				}
				StepBossEnd(C, O);
				Haste() = 0;
				O.Y += O.SpeedY;
				O.SpeedY += C.S.Gravity;
				if (C.TestPoint(O.X, O.Y + O.SpeedY + 20 * Pixel) == 1)
				{
					if (O.Counter < BurnsUntil)
					{
						BurnHereAndThere(C, O);
					}
					O.SpeedY = 0;
					return (C.S.Steps & 7) >= 4;
				}
				return true;
			}

			void HatchCrab() const
			{
				constexpr int32 HatchesAt = 0x46;
				constexpr int32 Rested = 0x8c;
				++O.Counter;
				if (O.Counter == HatchesAt)
				{
					if (const int32 Added = AddObject(C, O.X, O.Y + 32 * Pixel, Thing::Crab, Index); Added > 0)
					{
						C.Object(Added).State = ObjectState::Falls;
					}
					C.PlaySoundAt(O, OneSoundOf(C, std::array{0x8e, 0x8f, 0x90, 0x91}));
				}
				if (O.Counter > Rested)
				{
					O.State = ObjectState::Flies;
					O.Counter = 0;
				}
			}

			void FlyAfterPlayer() const
			{
				constexpr int32 SeesWithin = 160000;
				constexpr int32 Above = 100 * Pixel;
				constexpr int32 MostTilt = 0x14;
				constexpr int32 MostTiltBare = 10;
				const bool bBare = O.State == IsBare;
				if (!bBare)
				{
					const int32 Direction = O.Direction < 1 ? -1 : 1;
					Tilt() += Direction;
					if (Tilt() * Direction > MostTilt)
					{
						O.Direction = static_cast<int8>(-Direction);
					}
				}
				Victim() = FindPlayer(C, Index, SeesWithin).Index;
				if (Victim() >= 0)
				{
					const FPlayer& P = C.Player(Victim());
					const int32 Most = Haste() * 0x2000;
					O.HomeX += std::clamp(P.X - O.HomeX, -Most, Most);
					O.HomeY += std::clamp(P.Y - O.HomeY - (bBare ? 0 : Above), -Most, Most);
				}
				Turn() += Haste();
				O.X = Sine(Turn()) * 0x40 + O.HomeX;
				O.Y = Cosine(Turn()) * 0x20 + O.HomeY;
				if (bBare && Victim() >= 0)
				{
					const int32 X = C.Player(Victim()).X;
					if ((O.X < X && Tilt() < MostTiltBare) || (X < O.X && Tilt() > -MostTiltBare))
					{
						Tilt() += X < O.X ? -1 : 1;
					}
				}
			}

			/** It can be hurt while it is open. */
			void OpenAndShut() const
			{
				constexpr int32 ShutsSound = 0x1d7;
				constexpr int32 OpensSound = 0x1d6;
				const int32 Now = (Clock() + 1) & 0x1ff;
				Clock() = Now;
				const int32 Step = Now / 8 & 7;
				int32 Animation = Part::Open;
				bool bOpen = true;
				switch (Now >> 6)
				{
				case 2:
					Animation = Part::Shuts;
					bOpen = Step <= 3;
					break;
				case 3:
				case 4:
				case 5:
				case 6:
					Animation = Part::Shut;
					bOpen = false;
					break;
				case 7:
					Animation = Part::Opens;
					bOpen = Step >= 5;
					break;
				default:
					break;
				}
				if ((Now & 0x3f) == 0 && (Animation == Part::Shuts || Animation == Part::Opens))
				{
					C.PlaySoundAt(O, Animation == Part::Shuts ? ShutsSound : OpensSound);
				}
				O.Animation = C.AnimationOf(AnimationSet::Uterus, Animation);
				O.AnimationStep = static_cast<int8>(Step);
				O.Traits = bOpen ? ObjectTrait::HasOwnHits | ObjectTrait::NeverFreezes : 0;
			}
		};
	}

	void StepUterus(FStepContext& C, int32 Index)
	{
		constexpr uint8 Hatches = 0x16;
		const FUterus It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			return;
		case BossState::Comes:
			It.Appear();
			break;
		case BossState::IsOver:
			if (!It.FallDown())
			{
				return;
			}
			break;
		case ObjectState::Frozen:
			Thaw(O);
			break;
		default:
			if (It.Balls() == 0)
			{
				O.State = IsBare;
			}
			break;
		}
		if (O.State == IsBare)
		{
			It.Haste() = 8;
			++O.Counter;
		}
		else if (O.State == Hatches)
		{
			It.HatchCrab();
		}
		if (O.State == BossState::IsOver || It.Victim() >= 0)
		{
			TellStrength(C, Index);
		}
		if (O.State != BossState::IsOver && O.State != ObjectState::Frozen)
		{
			It.FlyAfterPlayer();
			It.OpenAndShut();
		}
		C.ShowTurned(Index, O.X, O.Y, 3, It.Tilt() / 2 - 0x40, OwnSize, C.FrameAt(O.Animation, O.AnimationStep), 0);
		It.Balls() = 0;
	}
}
