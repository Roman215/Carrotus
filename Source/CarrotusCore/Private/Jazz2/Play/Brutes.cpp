#include "Jazz2/Play/Enemies.h"
#include "Jazz2/Play/Players.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void StepHelmut(FStepContext& C, int32 Index)
	{
		constexpr int32 LooksAround = 0;
		constexpr int32 Walks = 1;
		constexpr int32 RestsAfter = 0x230;
		constexpr int32 LooksAfter = 0x8c;
		constexpr int32 SeesWithin = 0x2400;
		constexpr int32 HardDifficulty = 2;
		constexpr int32 LabRatWalks = 2;
		FObject& O = C.Object(Index);
		int32& Rounds = O.Own[5];
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = WalksOn;
			Rounds = static_cast<int32>(C.Random() & 0x1f) + 0x1e;
			return;
		case WalksOn:
			O.Animation = C.AnimationOf(AnimationSet::Helmut, Walks);
			O.SpeedX = Lumbering(O, 11, Pixel);
			Walk(C, Index);
			if (++O.Counter > RestsAfter)
			{
				O.Counter = 0;
				O.AnimationStep = 0;
				O.State = Rests;
				Rounds = static_cast<int32>(C.Random() & 3);
			}
			else if (O.Counter > LooksAfter && C.World.Difficulty == HardDifficulty)
			{
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0 && IsAhead(O, C.Player(Seen).X))
				{
					O.Counter = 0;
					O.State = Attacks;
					O.SpeedX = O.Direction * 3 * Pixel;
					O.AnimationStep = 0;
					O.Y -= 4 * Pixel;
					O.SpeedY = -4 * Pixel;
				}
			}
			return;
		case Attacks:
		{
			O.X += O.SpeedX;
			const int32 Front = FrontOf(C, O);
			if (C.TestPoint(O.X + Front, O.Y) == 1 || C.S.LastEvent == Event::StopsEnemies)
			{
				O.X -= O.SpeedX;
				O.SpeedX = -(O.SpeedX / 4);
				O.Direction = static_cast<int8>(-O.Direction);
			}
			if (C.TestPoint(O.X + Front, O.Y + FeetOf(C, O)) == 0)
			{
				FallHard(C, O);
			}
			else
			{
				O.State = WalksOn;
				O.AccelerationY = 0;
				O.SpeedY = 0;
				O.SpeedX = 0;
				O.Counter = 0;
			}
			O.Y += O.SpeedY;
			if (AnimateAfter(C, O, 6))
			{
				O.AnimationStep = 0;
			}
			break;
		}
		case ObjectState::Frozen:
			BreakOut(C, Index);
			return;
		case Rests:
			O.Animation = C.AnimationOf(AnimationSet::Helmut, LooksAround);
			AnimateAfter(C, O, 6);
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				if (--Rounds < 1)
				{
					// For one step it has a picture of the laboratory rat, or of whatever stands there without one.
					O.State = WalksOn;
					O.Animation = C.AnimationOf(AnimationSet::LabRat, LabRatWalks);
				}
				O.AnimationStep = 0;
			}
			break;
		case ObjectState::HemmedIn:
			MarchInPlace(C, Index);
			return;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}

	namespace
	{
		/** A blow that meets only those who are dying already. */
		void Slap(const FObject& O, FPlayer& P)
		{
			if (P.Dying > 0 && std::abs((P.X - O.X) / Pixel) < 0x40)
			{
				P.SpeedX = O.Direction * 16 * Pixel;
				P.SpeedY = -8 * Pixel;
				P.Helpless = 0x1e;
				P.IdleTime = 0;
			}
		}
	}

	void StepFatChick(FStepContext& C, int32 Index)
	{
		constexpr int32 Slaps = 0;
		constexpr int32 Walks = 1;
		constexpr int32 TurnsWithin = 0x1900;
		constexpr int32 SlapsWithin = 0x640;
		constexpr int32 SlapsAfter = 0x8c;
		constexpr std::array<int32, 4> SlapSounds{0xd3, 0xd4, 0xd5, 0xd5};
		FObject& O = C.Object(Index);
		int32& Victim = O.Own[2];
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = WalksOn;
			return;
		case WalksOn:
			O.SpeedX = Lumbering(O, 11, Pixel);
			Walk(C, Index);
			++O.Counter;
			if (C.World.Difficulty > 0)
			{
				if (const int32 Seen = FindPlayer(C, Index, TurnsWithin).Index; Seen >= 0 && std::abs(C.Player(Seen).X - O.X) > 16 * Pixel)
				{
					LookAt(O, C.Player(Seen).X);
				}
			}
			if (O.Counter > SlapsAfter)
			{
				if (const int32 Seen = FindPlayer(C, Index, SlapsWithin).Index; Seen >= 0 && IsAhead(O, C.Player(Seen).X))
				{
					O.State = Attacks;
					O.SpeedX = 0;
					O.Counter = 0;
					Victim = Seen;
					ChangeTo(C, O, AnimationSet::FatChick, Slaps);
				}
			}
			return;
		case Attacks:
			if (++O.Counter > 4)
			{
				O.Counter = 0;
				++O.AnimationStep;
				if (O.AnimationStep == 5)
				{
					C.PlaySoundAt(O, OneSoundOf(C, SlapSounds));
				}
				if (O.AnimationStep >= C.FrameCount(O.Animation))
				{
					O.State = WalksOn;
					ChangeTo(C, O, AnimationSet::FatChick, Walks);
				}
			}
			if (O.AnimationStep > 4 && O.AnimationStep < 7)
			{
				Slap(O, C.Player(Victim));
			}
			C.ShowStep(O);
			C.Show(Index);
			return;
		case ObjectState::HemmedIn:
			MarchInPlace(C, Index);
			return;
		default:
			StepAsUsual(C, Index);
			return;
		}
	}

	void StepDemon(FStepContext& C, int32 Index)
	{
		constexpr int32 Stands = 0;
		constexpr int32 Charges = 1;
		constexpr int32 Runs = 2;
		constexpr int32 Stops = 3;
		constexpr int32 LooksAfter = 0x8c;
		constexpr int32 LosesBeyond = 0x2400;
		constexpr int32 SeesWithin = 0x10000;
		constexpr int32 ChargeSound = 0x65;
		constexpr int32 RunSound = 0xb4;
		constexpr int32 StandSound = 0x6f;
		constexpr uint8 SlowsDown = 0x1e;
		FObject& O = C.Object(Index);
		switch (O.State)
		{
		case ObjectState::Starts:
			StandOnGround(C, Index);
			O.State = Rests;
			return;
		case WalksOn:
			O.SpeedX = Lumbering(O, 11, 2 * Pixel);
			Walk(C, Index);
			// It means to ask whether the nearest player is ahead, but does so when there is none: only looking left can it lose sight.
			if (++O.Counter > LooksAfter && FindPlayer(C, Index, LosesBeyond).Index < 0 && IsAhead(O, 0))
			{
				O.State = SlowsDown;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Demon, Stops);
			}
			return;
		case Chases:
			if (AnimateAfter(C, O, 4))
			{
				O.State = WalksOn;
				ChangeTo(C, O, AnimationSet::Demon, Runs);
				C.PlaySoundAt(O, RunSound);
			}
			break;
		case Rests:
			O.Animation = C.AnimationOf(AnimationSet::Demon, Stands);
			ShowAtTime(C, O, C.S.Steps >> 2);
			if ((C.S.Steps & 3) == 0 && O.AnimationStep == 5)
			{
				C.PlaySoundAt(O, StandSound);
			}
			C.Show(Index);
			if (++O.Counter > LooksAfter)
			{
				if (const int32 Seen = FindPlayer(C, Index, SeesWithin).Index; Seen >= 0)
				{
					LookAt(O, C.Player(Seen).X);
					if (IsLevelWith(O, C.Player(Seen).Y))
					{
						O.Counter = 0;
						O.State = Chases;
						ChangeTo(C, O, AnimationSet::Demon, Charges);
						C.PlaySoundAt(O, ChargeSound);
					}
				}
			}
			return;
		case SlowsDown:
			O.SpeedX = O.SpeedX * 7 / 8;
			O.X += O.SpeedX;
			if (AnimateAfter(C, O, 4))
			{
				O.State = Rests;
				O.Counter = 0;
				ChangeTo(C, O, AnimationSet::Demon, Stands);
			}
			break;
		case ObjectState::HemmedIn:
			MarchInPlace(C, Index);
			return;
		default:
			StepAsUsual(C, Index);
			return;
		}
		C.ShowStep(O);
		C.Show(Index);
	}
}
