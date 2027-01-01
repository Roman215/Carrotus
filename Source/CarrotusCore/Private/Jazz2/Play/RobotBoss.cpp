#include "Jazz2/Play/RobotBoss.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;
	using namespace RobotState;

	namespace
	{
		namespace Part
		{
			constexpr int32 Shot = 0;
			constexpr int32 AimsGun = 1;
			constexpr int32 Shoots = 2;
			constexpr int32 Drops = 3;
			constexpr int32 Stamps = 4;
			constexpr int32 LowersGun = 5;
			constexpr int32 FirstPiece = 6;
			constexpr int32 Walks = 0x0f;
			constexpr int32 Lands = 0x11;
		}
	}

	void StepRobotPiece(FStepContext& C, int32 Index)
	{
		constexpr uint8 Bounces = 0x10;
		constexpr uint8 Lies = 0x11;
		constexpr int32 FlickersFrom = 0x8c;
		constexpr int32 GoneFrom = 0xd2;
		FObject& O = C.Object(Index);
		int32& LainFor = O.Own[2];
		const int32 Clang = O.Own[7];
		const auto Chance = [&C] { return static_cast<int32>(C.Random() & 0x7fff); };
		switch (O.State)
		{
		case ObjectState::Defeated:
		case ObjectState::FallsAsleep:
			DeleteObject(C, Index);
			return;
		case ObjectState::Starts:
			O.X += Chance() - 0x3fff;
			O.Y -= 0x4000 + Chance();
			O.SpeedX = (Chance() - 0x3fff) * 0x10;
			O.SpeedY = (Chance() - 0x4000) * 0x10;
			if (O.SpeedX < 0)
			{
				O.Direction = -1;
			}
			O.State = Bounces;
			O.AnimationStep = static_cast<int8>(static_cast<int32>(C.Random() & 0x3fff) % std::max(C.FrameCount(O.Animation), 1));
			break;
		case Bounces:
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			if (C.TestPoint(O.X, O.Y + 5 * Pixel) == 0)
			{
				O.SpeedY += GravityAt(C, O.Y);
				break;
			}
			if (Clang != 0)
			{
				C.PlaySoundAt(O, Clang, std::abs(O.SpeedY / 0x2000) + 0x20, 22050 - static_cast<int32>(C.Random() & 0xfff));
			}
			O.SpeedY = -(O.SpeedY / 2);
			if (std::abs(O.SpeedY) < Pixel / 4)
			{
				O.State = Lies;
				LainFor = static_cast<int32>(C.Random() & 0x3f);
			}
			break;
		case Lies:
			++LainFor;
			if (LainFor >= GoneFrom)
			{
				DeleteObject(C, Index);
			}
			else if (LainFor > FlickersFrom && ((C.S.Steps - 1) & 1) != 0)
			{
				return;
			}
			break;
		default:
			break;
		}
		if ((C.S.Steps & 3) == 0)
		{
			C.Animate(O);
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	namespace
	{
		struct FRobot
		{
			static constexpr uint8 Aims = 7;
			static constexpr uint8 AimsAnew = 0x10;
			static constexpr uint8 WaitsToEnter = 0x1f;

			FStepContext& C;
			int32 Index;
			FObject& O;

			int32& Victim() const { return O.Own[2]; }
			/** Its speed while it walks, the shots it has left while it aims. */
			int32& Pace() const { return O.Own[3]; }
			int32& ShotsLeft() const { return O.Own[3]; }
			int32& StepsPerSound() const { return O.Own[4]; }
			int32& ShotSpeed() const { return O.Own[4]; }
			int32& LastStepSound() const { return O.Own[5]; }
			/** Pieces that fly off it at the end of the step, and to which side. */
			int32& Pieces() const { return O.Own[6]; }
			int32& PiecesSide() const { return O.Own[7]; }

			void WalkFast() const
			{
				StepsPerSound() = 2;
				Pace() = 2 * Pixel;
			}

			void FallApart() const
			{
				constexpr int32 Lasts = 0x117;
				O.Counter = std::min(O.Counter, 0) - 1;
				if (O.Counter < -Lasts)
				{
					C.Object(O.Maker).State = DevanIsLeft;
					C.Object(O.Maker).Counter = 0;
					DeleteObject(C, Index);
					return;
				}
				Pieces() = static_cast<int32>(C.Random() & 3);
				PiecesSide() = 0;
				BurnHereAndThere(C, O);
				for (FPlayer& P : C.S.Players)
				{
					if (P.CameraTravel == 0 && P.bPlays)
					{
						P.CameraTravel = 1;
						P.CameraTravelX = O.X;
						P.CameraTravelY = O.Y;
					}
				}
				const int32 Y = O.Y;
				O.Y += static_cast<int32>(C.Random() & 0x7fff) * 4 - 0xfffc;
				C.Show(Index);
				O.Y = Y;
			}

			void Stamp() const
			{
				if ((O.Counter & 7) == 7)
				{
					if (!C.Animate(O))
					{
						if (O.AnimationStep == 1)
						{
							C.PlaySoundAt(O, 0x17e);
						}
						else if (O.AnimationStep == 3)
						{
							C.PlaySoundAt(O, 0x17f);
						}
					}
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void GoOn() const
			{
				constexpr int32 FirstStepSound = 0x194;
				constexpr int32 Hiss = 0x17c;
				O.SpeedX = (Sine((C.S.Steps & 0xf) * 0x20) + Pace()) * O.Direction;
				O.SpeedY = 0;
				Walk(C, Index);
				if (O.Counter % StepsPerSound() != 0)
				{
					return;
				}
				if (O.AnimationStep == 1 || O.AnimationStep == 5)
				{
					C.PlaySoundAt(O, FirstStepSound + LastStepSound(), 0x80);
					LastStepSound() = (LastStepSound() + 1) % 3;
				}
				else if (O.AnimationStep == 3 || O.AnimationStep == 7)
				{
					C.PlaySoundAt(O, Hiss, 100);
				}
			}

			void ThinkAgain() const
			{
				constexpr int32 SeesWithin = 160000;
				constexpr int32 ShootsWithin = 0x2400;
				if (O.Counter <= 0x23)
				{
					return;
				}
				if ((C.Random() & 1) != 0)
				{
					O.Counter = 0;
					return;
				}
				const FNearest Seen = FindPlayer(C, Index, SeesWithin);
				if (Seen.Index < 0)
				{
					return;
				}
				Victim() = Seen.Index;
				O.Direction = C.Player(Seen.Index).X < O.X ? -1 : 1;
				if (Seen.Distance < ShootsWithin)
				{
					BeginToAim();
					ShotSpeed() = Seen.Distance << 5;
				}
				else if (O.State == Rests)
				{
					if ((C.Random() & 1) == 0)
					{
						StepsPerSound() = 4;
						Pace() = 0xc000;
					}
					else
					{
						WalkFast();
					}
					O.Counter = 0;
					O.State = WalksOn;
					O.Animation = C.AnimationOf(AnimationSet::Robot, Part::Walks);
				}
			}

			void BeginToAim() const
			{
				ShotsLeft() = static_cast<int32>(C.Random() & 3) + 1;
				O.State = Aims;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Robot, Part::AimsGun);
			}

			void Shoot() const
			{
				constexpr int32 Flash = 0x50;
				O.Frame = C.FrameAt(O.Animation, O.AnimationStep);
				if (FObject* const Shot = AddEnemyShot(C, Index, EBehaviour::Shot, C.AnimationOf(AnimationSet::Robot, Part::Shot)))
				{
					Shot->SpeedX = ShotSpeed() * O.Direction;
					Shot->Direction = O.Direction;
					Shot->AccelerationY = 0x1000;
					Shot->Y += 5 * Pixel;
					Shot->X += O.Direction * 16 * Pixel;
					Shot->Damage() = 2;
					Shot->LightType = 2;
					Shot->LastAnimation = C.AnimationOf(AnimationSet::Ammo, Flash);
					Shot->State = ObjectState::Flies;
				}
				C.PlaySoundAt(O, 0x193);
				C.PlaySoundAt(O, 0x191);
			}

			void Aim() const
			{
				constexpr int32 GunMoves = 0x18f;
				const auto Shows = [this](int32 Number) { return O.Animation == C.AnimationOf(AnimationSet::Robot, Number); };
				if (++O.Counter > 4)
				{
					O.Counter = 0;
					++O.AnimationStep;
					const bool bRaises = Shows(Part::AimsGun);
					const bool bShoots = Shows(Part::Shoots);
					const bool bLowers = Shows(Part::LowersGun);
					if (bShoots && O.AnimationStep == 3)
					{
						Shoot();
					}
					else if ((bRaises || bLowers) && O.AnimationStep == 1)
					{
						C.PlaySoundAt(O, GunMoves);
					}
					else if ((bRaises || bLowers) && O.AnimationStep == 5)
					{
						C.PlaySoundAt(O, bRaises ? 0x17a : 0x17b);
					}
					if (O.AnimationStep >= C.FrameCount(O.Animation))
					{
						if (bRaises)
						{
							O.Animation = C.AnimationOf(AnimationSet::Robot, Part::Shoots);
						}
						else if (bShoots)
						{
							if (--ShotsLeft() < 1 || !IsAhead(O, C.Player(Victim()).X))
							{
								O.Animation = C.AnimationOf(AnimationSet::Robot, Part::LowersGun);
							}
						}
						else if (bLowers)
						{
							O.State = Rests;
							O.Animation = C.AnimationOf(AnimationSet::Robot, Part::Stamps);
						}
						O.AnimationStep = 0;
					}
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			void Enter() const
			{
				if (++O.Counter > 4)
				{
					O.Counter = 0;
					++O.AnimationStep;
				}
				const bool bDrops = O.Animation == C.AnimationOf(AnimationSet::Robot, Part::Drops);
				if (bDrops)
				{
					if (!IsInGround(C, O))
					{
						O.Y += Pixel;
					}
					else
					{
						O.Animation = C.AnimationOf(AnimationSet::Robot, Part::Lands);
					}
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.AnimationStep = 0;
					if (!bDrops)
					{
						O.Animation = C.AnimationOf(AnimationSet::Robot, Part::Walks);
						O.State = WalksOn;
						WalkFast();
						StandOnGround(C, Index);
					}
				}
				C.ShowStep(O);
				C.Show(Index);
			}

			/** The weaker it is, the more kinds of pieces come off. */
			void ThrowPiece() const
			{
				constexpr std::array<int32, 9> Clangs{0x18a, 0x18b, 0x18c, 0x18d, 0x178, 0x179, 0x192, 0x176, 0x177};
				const int32 Added = AddObject(C, O.X, O.Y - static_cast<int32>(C.Random() & 0x7fff) * 0x20, Thing::Splinter, 0);
				if (Added <= 0)
				{
					return;
				}
				FObject& Piece = C.Object(Added);
				Piece.Behaviour = EBehaviour::RobotPiece;
				const uint32 Kind = O.Health < 10 ? (C.Random() & 0x1f) % 9 : O.Health < 20 ? (C.Random() & 0x1f) % 6 : (C.Random() & 0xff) % 3;
				Piece.Own[7] = Clangs[Kind];
				Piece.Animation = C.AnimationOf(AnimationSet::Robot, Part::FirstPiece + static_cast<int32>(Kind));
				const auto Chance = [this] { return static_cast<int32>(C.Random() & 0x7fff); };
				if (PiecesSide() == 0)
				{
					Piece.SpeedX = (Chance() - 0x3fff) * 0x10;
					Piece.SpeedY = (0x1000 - Chance()) * 0x20;
				}
				else
				{
					Piece.SpeedX = (Chance() + 0x1000) * PiecesSide() * -8;
					Piece.Direction = static_cast<int8>(-PiecesSide());
					Piece.SpeedY = (12000 - Chance()) * 0x10;
				}
				Piece.State = ObjectState::Settles;
				Piece.AnimationStep = static_cast<int8>(static_cast<int32>(C.Random() & 0x1f) % std::max(C.FrameCount(Piece.Animation), 1));
				Piece.Light = static_cast<int8>(C.Random() & 1);
				Piece.LightType = static_cast<uint8>(Piece.Light);
			}
		};
	}

	void StepRobotBoss(FStepContext& C, int32 Index)
	{
		const FRobot It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			O.State = FRobot::WaitsToEnter;
			break;
		case ObjectState::Defeated:
			It.FallApart();
			break;
		case ObjectState::FallsAsleep:
			O.State = O.StateBefore;
			break;
		case WalksOn:
		case Rests:
			++O.Counter;
			if (O.State == Rests)
			{
				It.Stamp();
			}
			else
			{
				It.GoOn();
			}
			It.ThinkAgain();
			break;
		case FRobot::AimsAnew:
			It.BeginToAim();
			It.Aim();
			break;
		case FRobot::Aims:
			It.Aim();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			C.Show(Index);
			break;
		case Enters:
			It.Enter();
			break;
		case FRobot::WaitsToEnter:
			AnimateSlowly(C, O);
			C.Show(Index);
			break;
		default:
			break;
		}
		O.StateBefore = O.State;
		if (O.State != FRobot::WaitsToEnter)
		{
			for (FPlayer& P : C.S.Players)
			{
				if (P.bPlays)
				{
					P.Boss = P.Finished == 0 ? Index : P.Boss > 0 ? FPlayer::BossBeaten : P.Boss;
				}
			}
		}
		if (It.Pieces() != 0)
		{
			do
			{
				It.ThrowPiece();
			} while (--It.Pieces() > 0);
		}
	}
}
