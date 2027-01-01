#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** The five ways of waiting, as poses. */
		constexpr int32 Waits = Pose::FirstIdle;
		constexpr int32 WaitsOne = Pose::FirstIdle + 1;
		constexpr int32 WaitsTwo = Pose::FirstIdle + 2;
		constexpr int32 WaitsThree = Pose::FirstIdle + 3;
		constexpr int32 WaitsFour = Pose::FirstIdle + 4;

		/** 5 to 8 steps a picture, so that nobody waits like clockwork. */
		int32 SomeSteps(FStepContext& C)
		{
			return 8 - static_cast<int32>(C.Random() & 3);
		}

		void BeginIdle(FStepContext& C, FPlayer& P, int32 Kind, int32 StepsPerFrame)
		{
			P.IdleKind = Kind;
			P.AnimationHolds = 0;
			ShowOnce(C, P, Kind, StepsPerFrame);
		}

		void AnimateIdleJazz(FStepContext& C, FPlayer& P)
		{
			if (!Shows(C, P, P.IdleKind))
			{
				constexpr std::array<int32, 5> Kinds{WaitsThree, WaitsOne, WaitsTwo, WaitsFour, Waits};
				const int32 Kind = Kinds[(C.Random() & 0x7fff) % Kinds.size()];
				BeginIdle(C, P, Kind, Kind == Waits ? SomeSteps(C) : 7);
			}
			else if (P.AnimationHolds == 0)
			{
				P.IdleTime = 0x46;
				Show(C, P, Pose::Stands, 8);
			}
			if (P.SinceFrame != 0)
			{
				return;
			}
			struct FCue
			{
				int32 Pose;
				int32 Step;
				int32 Sound;
			};
			constexpr std::array<FCue, 9> Cues{{
				{WaitsOne, 0x07, 0xac},
				{WaitsOne, 0x0d, 0x59},
				{WaitsOne, 0x15, 0x59},
				{WaitsOne, 0x1a, 0x5b},
				{WaitsOne, 0x1f, 0x54},
				{WaitsOne, 0x24, 0x7b},
				{WaitsTwo, 0x03, 0x10d},
				{WaitsTwo, 0x0b, 0x110},
				{WaitsThree, 0x03, 0x116},
			}};
			for (const FCue& Cue : Cues)
			{
				if (Shows(C, P, Cue.Pose) && P.AnimationStep == Cue.Step)
				{
					C.PlaySoundAt(P.X, P.Y, Cue.Sound);
				}
			}
		}

		/** A saucer comes, takes Spaz away and brings him back somewhat changed. */
		void MeetSaucer(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Leaves = 0x15e;
			constexpr int32 TakesHim = 0x118;
			constexpr int32 IsBack = 0x22e;
			constexpr int32 SaucerAnimation = 2;
			P.Direction = 1;
			if (P.IdleTime < Leaves)
			{
				const int32 X = (0x8c - P.IdleTime) * 0x100000 / 0x15 + 0xb40000 + P.X;
				const int32 Y = P.Y + Sine(P.IdleTime + 0x74) * -100 + 0x100000;
				if ((C.S.Steps & 3) == 0 && (C.Random() & 0x0f) == 0)
				{
					C.PlaySoundAt(X, Y, 0x1ac);
				}
				C.ShowFrame(X, Y, 3, 1, EDrawMode::Plain, 0, C.FrameAt(C.AnimationOf(AnimationSet::SpazTwo, SaucerAnimation), (C.S.Steps >> 3) & 7));
				P.SaucerTime = P.IdleTime;
				if (P.IdleTime < TakesHim)
				{
					Show(C, P, Waits, 8);
					return;
				}
				ShowStill(C, P, 0, std::min((P.IdleTime - TakesHim) / 7, 3));
				P.Animation = C.AnimationOf(AnimationSet::SpazTwo, 0);
				return;
			}
			if (P.IdleTime > IsBack)
			{
				P.SaucerTime = 0;
			}
			if (IsAtStep(P, 0x0a) || IsAtStep(P, 0x0f) || IsAtStep(P, 0x14))
			{
				C.PlaySoundAt(P.X, P.Y, 0x1aa);
			}
			else if (IsAtStep(P, 0x1a))
			{
				C.PlaySoundAt(P.X, P.Y, 0x1ad);
			}
			const int32 Lands = C.AnimationOf(AnimationSet::SpazTwo, 1);
			if (P.AnimationHolds != 0)
			{
				return;
			}
			if (P.Animation == Lands)
			{
				P.IdleTime = 0;
				P.IdleKind = Waits;
				return;
			}
			ShowOnce(C, P, 0, 8);
			P.Animation = Lands;
		}

		void ChooseIdleSpaz(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			P.IdleTime = 0;
			P.AnimationHolds = 0;
			const uint32 Drawn = C.Random() & 7;
			if (Drawn == 1)
			{
				BeginIdle(C, P, WaitsOne, SomeSteps(C));
			}
			else if (Drawn == 3)
			{
				BeginIdle(C, P, WaitsThree, 8);
			}
			else if (Drawn == 5)
			{
				BeginIdle(C, P, WaitsFour, 8);
				if (const int32 Saucer = AddObject(C, P.X, P.Y, Thing::LandingPiece, MakerOf(Index)); Saucer > 0)
				{
					C.Object(Saucer).Behaviour = EBehaviour::Saucer;
				}
			}
			else if (Drawn == 7 && P.SinceSaucer == 0)
			{
				P.IdleKind = WaitsTwo;
			}
			else if (P.IdleKind != Waits)
			{
				BeginIdle(C, P, Waits, 8);
			}
		}

		/** False when Spaz has nothing to do yet and just stands. */
		bool AnimateIdleSpaz(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			if (P.IdleTime < 0x8d)
			{
				if (!Shows(C, P, P.IdleKind) || P.SinceFrame != 0)
				{
					return false;
				}
				if (P.IdleKind == WaitsOne && P.AnimationStep == 3)
				{
					const int32 Rate = static_cast<int32>(C.Random() & 0x0f) * 0x100 + 0x2b11;
					C.PlaySoundAt(P.X, P.Y, (C.Random() & 1) == 0 ? 0x1b2 : 0x1b0, 0, Rate);
				}
				else if (P.IdleKind == WaitsThree && P.AnimationStep == 5)
				{
					C.PlaySoundAt(P.X, P.Y, 0x1ab, 0, 0x5622);
				}
				return true;
			}
			if (Shows(C, P, P.IdleKind) && P.AnimationHolds == 0)
			{
				P.IdleTime = 1;
				Show(C, P, Pose::Stands, 8);
			}
			else if (P.IdleKind == WaitsTwo)
			{
				MeetSaucer(C, P);
			}
			else if (!Shows(C, P, P.IdleKind))
			{
				ChooseIdleSpaz(C, Index);
			}
			return true;
		}

		void AnimateIdleLori(FStepContext& C, FPlayer& P)
		{
			P.IdleTime = 0;
			switch (C.Random() & 7)
			{
			case 2:
				BeginIdle(C, P, WaitsOne, 8);
				break;
			case 3:
				BeginIdle(C, P, WaitsTwo, SomeSteps(C));
				break;
			case 4:
				BeginIdle(C, P, WaitsThree, SomeSteps(C));
				break;
			default:
				BeginIdle(C, P, Waits, SomeSteps(C));
				break;
			}
		}

		/** He waits as he does at home: the same each time, and for as long. False while he just stands. */
		bool AnimateIdleFirstJazz(FStepContext& C, FPlayer& P)
		{
			const FFirstJazz& Jazz = *C.World.FirstJazz;
			const int32 Stood = P.IdleTime % (Jazz.StandsFor + Jazz.WaitsFor);
			if (Stood < Jazz.StandsFor)
			{
				return false;
			}
			if (Stood == Jazz.StandsFor)
			{
				P.AnimationHolds = 0;
				P.AnimationStep = 0;
				P.SinceFrame = 0;
				C.PlaySoundAt(P.X, P.Y, Jazz.WaitSound);
			}
			Show(C, P, Waits, 5);
			return true;
		}

		void LookUp(FStepContext& C, FPlayer& P)
		{
			++P.LookTime;
			P.LastLook = C.S.Steps;
			ShowStill(C, P, Pose::LooksUp, P.LookTime < 8 ? 0 : 1);
			if (P.LookTime > 0x1e)
			{
				P.LookOffset -= P.LookOffset > 0 ? 4 : P.LookOffset > -0x3c ? 1 : 0;
			}
		}
	}

	void AnimateIdle(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		if (P.Character == Character::Jazz && P.IdleTime > 0xd2)
		{
			AnimateIdleJazz(C, P);
			return;
		}
		if (P.Character == Character::Spaz && AnimateIdleSpaz(C, Index))
		{
			return;
		}
		if (P.Character == Character::Lori && P.IdleTime > 0x8c)
		{
			AnimateIdleLori(C, P);
			return;
		}
		if (IsFirstJazz(P) && AnimateIdleFirstJazz(C, P))
		{
			return;
		}
		const bool bPushesRight = P.StickX > 0 && (!P.bRoomRight || P.TouchedObject != 0);
		const bool bPushesLeft = P.StickX < 0 && (!P.bRoomLeft || P.TouchedObject != 0);
		if (bPushesRight || bPushesLeft)
		{
			++P.PushTime;
			P.LastPush = C.S.Steps;
			Show(C, P, P.PushTime < 0x11 ? Pose::Stands : Pose::Pushes, 8);
		}
		else if (P.StickY < 0)
		{
			LookUp(C, P);
		}
		else
		{
			// Without a sign, as in the original: in the first steps the last crouch is long ago.
			const uint32 LastCrouch = static_cast<uint32>(P.LastCrouch);
			const uint32 Now = static_cast<uint32>(C.S.Steps);
			if (Now <= LastCrouch || LastCrouch <= Now - 4)
			{
				Show(C, P, Pose::Stands, 8);
			}
			else
			{
				ShowStill(C, P, Pose::Crouches, 0);
			}
		}
	}
}
