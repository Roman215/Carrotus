#include "Jazz2/Play/DevanBoss.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void FDevan::Come() const
	{
		constexpr int32 ComesAfter = 0x46;
		if (++O.Counter > ComesAfter)
		{
			O.Direction = -1;
			Begin(Arrives, ComesIn);
			C.PlaySoundAt(O, 0x4a, 10);
			C.PlaySoundAt(O, 0xb0, 0x80, 22050);
			O.Own[9] = 0;
		}
	}

	void FDevan::Arrive() const
	{
		if (AnimateAfter(C, O, 6))
		{
			Change(LaughsLoud);
			StandOnGround(C, Index);
			O.State = Laughs;
			O.AnimationStep = 0;
			C.PlaySoundAt(O, 0xb9);
		}
		ShowNow();
	}

	void FDevan::Laugh() const
	{
		constexpr int32 LaughsFor = 0x8c;
		ShowAtTime(C, O, ++O.Counter / 6);
		if (O.Counter > LaughsFor)
		{
			O.Counter = 0;
			RunAgain();
		}
		ShowNow();
	}

	void FDevan::ShootOn() const
	{
		constexpr int32 SeesWithin = 0x16400;
		constexpr int32 ShootsWithin = 60000;
		constexpr int32 MostShots = 10;
		Change(Shoot);
		if (++O.Counter > 3)
		{
			O.Counter = 0;
			++O.AnimationStep;
			if (O.AnimationStep == 5)
			{
				if (FObject* const Shot = AddShot(Bullet, 0x46))
				{
					Shot->SpeedX = (C.World.Difficulty + 4) * O.Direction * Pixel;
					Shot->SpeedY = 0;
				}
				C.PlaySoundAt(O, 0xba);
			}
			else if (O.AnimationStep == 6)
			{
				if (ShotsInRow() < MostShots)
				{
					const FNearest Seen = Look(SeesWithin);
					const FPlayer& P = C.Player(Victim());
					if (Seen.Index >= 0 && IsAhead(O, P.X) && std::abs((P.Y - O.Y) / Pixel) < 0x20 && Seen.Distance < ShootsWithin && P.CrouchTime == 0)
					{
						O.AnimationStep = 4;
						++ShotsInRow();
					}
				}
			}
			else if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				RunAgain();
			}
		}
		ShowNow();
	}

	void FDevan::Jump() const
	{
		constexpr int32 LeavesGround = 0xe;
		const int32 Count = C.FrameCount(O.Animation);
		++O.Counter;
		O.AnimationStep = static_cast<int8>(std::min(static_cast<int32>(static_cast<int8>(O.Counter / 2)), Count - 1));
		if (O.Counter >= LeavesGround)
		{
			O.SpeedY = (O.SpeedY > -1 ? -5 * Pixel : O.SpeedY) + C.S.Gravity;
			if (O.SpeedY > -1)
			{
				O.State = ObjectState::Falls;
				O.Counter = 0;
				Change(Leap);
				Time() = 0x10;
			}
			O.Y += O.SpeedY;
		}
		O.X += O.SpeedX;
		StayInLevel();
		ShowNow();
	}

	void FDevan::Fall() const
	{
		constexpr int8 LastFalling = 0x16;
		if (++O.Counter > 2)
		{
			O.Counter = 0;
			++O.AnimationStep;
			O.AnimationStep = std::min(O.AnimationStep, LastFalling);
		}
		O.SpeedY = std::min(O.SpeedY + C.S.Gravity, 6 * Pixel);
		O.X += O.SpeedX;
		O.Y += O.SpeedY;
		StayInLevel();
		O.Frame = C.FrameAt(O.Animation, 0);
		if (++Time() > 8 && IsInGround(C, O))
		{
			O.Y -= 6 * Pixel;
			StandOnGround(C, Index);
			O.State = Lands;
			O.AnimationStep = LastFalling;
			O.Counter = 0;
			O.SpeedY = 0;
			O.SpeedX = 0;
			Time() = 0;
			C.PlaySoundAt(O, 0xb7);
		}
		ShowNow();
	}

	void FDevan::Land() const
	{
		if (++O.Counter > 2)
		{
			O.Counter = 0;
			if (AnimateToEnd(C, O))
			{
				O.State = WalksOn;
				Phase() = BeginsToRun;
				LookBack(O, C.Player(Victim()).X);
			}
		}
		ShowNow();
	}

	void FDevan::MoveAlong() const
	{
		constexpr int32 Speed = 4 * Pixel;
		O.SpeedX = O.Direction * Speed;
		O.X += O.SpeedX;
		const int32 Front = FrontOf(C, O);
		const FLoadedFrame& Frame = C.FrameOf(O);
		const int32 Feet = (Frame.Hot.Y - Frame.Cold.Y) * Pixel;
		const int32 Knees = Feet - 16 * Pixel;
		const bool bGround = C.TestPoint(O.X + Front, O.Y + Feet) != 0;
		const bool bWall = C.TestPoint(O.X + Front, O.Y + Knees) == 1;
		const bool bIsStopped = C.S.LastEvent == Event::StopsEnemies;
		if (O.Direction > 0 && O.X > C.World.RightEnd())
		{
			O.Direction = -1;
			O.X -= Speed;
		}
		if (!bWall && bGround && !bIsStopped)
		{
			return;
		}
		if (C.TestPoint(O.X - Front, O.Y + Knees) == 1)
		{
			O.State = TurnsHome;
		}
		else if (bWall)
		{
			O.X -= O.SpeedX;
			O.Direction = static_cast<int8>(-O.Direction);
		}
		else
		{
			O.SpeedY = 0x400;
			Time() = 0;
			Begin(ObjectState::Falls, Leap);
			O.AnimationStep = 0x0e;
		}
	}

	void FDevan::ChooseAttack() const
	{
		constexpr int32 SeesWithin = 0x10000;
		constexpr int32 ShootsWithin = 40000;
		constexpr int32 DucksBeyond = 0x4000;
		constexpr int32 HasJustFired = 0x14;
		const FNearest Seen = Look(SeesWithin);
		const FPlayer& P = C.Player(Victim());
		if (Seen.Index < 0 || !IsAhead(O, P.X))
		{
			return;
		}
		if (std::abs(P.Y - O.Y) / Pixel < 0x20)
		{
			if (P.CrouchTime == 0)
			{
				if (Seen.Distance < ShootsWithin && (C.Random() & 7) < 4)
				{
					O.State = Shoots;
					ShotsInRow() = 0;
				}
				else if (Seen.Distance > DucksBeyond && P.SinceFire < HasJustFired)
				{
					O.State = Ducks;
				}
			}
		}
		else if (O.Y > O.HomeY - 32 * Pixel)
		{
			O.State = Leaps;
			Change(Leap);
			O.SpeedX = O.Direction * 3 * Pixel;
			C.PlaySoundAt(O, 0xb8, 0x20);
		}
		if (O.State != WalksOn)
		{
			O.AnimationStep = 0;
			O.Counter = 0;
		}
	}

	void FDevan::RunOn() const
	{
		++O.Counter;
		if (Phase() == BeginsToRun)
		{
			Change(StartToRun);
			if (O.Counter > 3)
			{
				O.Counter = 0;
				if (AnimateToEnd(C, O))
				{
					Phase() = IsRunning;
				}
			}
		}
		else if (Phase() == IsRunning)
		{
			Change(Run);
			MoveAlong();
			if (++Time() > 0xf)
			{
				Time() = 0;
				ChooseAttack();
			}
			if (O.Counter > 5)
			{
				O.Counter = 0;
				C.Animate(O);
			}
		}
		else
		{
			Phase() = Stops;
			Change(Brake);
			O.SpeedX = 0;
			O.SpeedY = 0;
			if (O.Counter > 3)
			{
				O.Counter = 0;
				C.Animate(O);
			}
		}
		ShowNow();
	}

	void FDevan::DuckDown() const
	{
		Change(Duck);
		if (AnimateAfter(C, O, 2))
		{
			RunAgain();
		}
		ShowNow();
	}

	void StepDevilDevan(FStepContext& C, int32 Index)
	{
		const FDevan It{C, Index, C.Object(Index)};
		FObject& O = It.O;
		switch (O.State)
		{
		case ObjectState::Starts:
			if (IsBossCalled(C))
			{
				O.State = BossState::Comes;
			}
			return;
		case FDevan::Changes:
			It.ChangeShape();
			break;
		case ObjectState::Defeated:
			Defeat(C, Index);
			break;
		case ObjectState::FallsAsleep:
			PutToSleep(C, Index);
			break;
		case FDevan::TurnsHome:
			O.State = WalksOn;
			O.Direction = O.X < O.HomeX ? 1 : -1;
			It.Phase() = FDevan::IsRunning;
			[[fallthrough]];
		case WalksOn:
			It.RunOn();
			break;
		case Leaps:
			It.Jump();
			break;
		case FDevan::Shoots:
			It.ShootOn();
			break;
		case ObjectState::Flies:
			It.Fly();
			break;
		case FDevan::Laughs:
			It.Laugh();
			break;
		case BossState::IsOver:
			It.Die();
			break;
		case ObjectState::Falls:
			It.Fall();
			break;
		case FDevan::Spits:
			It.Spit();
			break;
		case ObjectState::Frozen:
			Thaw(O);
			if (O.Frozen == 0)
			{
				AddIceShards(C, Index, EShards::Few);
			}
			C.Show(Index);
			break;
		case FDevan::Arrives:
			It.Arrive();
			break;
		case FDevan::Lands:
			It.Land();
			break;
		case BossState::Comes:
			It.Come();
			break;
		case FDevan::Ducks:
			It.DuckDown();
			break;
		default:
			break;
		}
		if (O.State == BossState::IsOver || It.Beside() >= 0)
		{
			TellStrength(C, Index);
		}
	}
}
