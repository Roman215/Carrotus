#include "Jazz2/Play/DevanBoss.h"

namespace Carrotus::Jazz2
{
	using namespace EnemyState;

	void FDevan::ChangeShape() const
	{
		struct FCue
		{
			int32 Step;
			int32 Sample;
		};
		constexpr std::array<FCue, 5> Cues{{{0x01, 0xbd}, {0x08, 0xbb}, {0x0d, 0xbe}, {0x14, 0xbc}, {0x16, 0xc1}}};
		Change(TurnsToDevil);
		if (++O.Counter >= 6)
		{
			O.Counter = 0;
			++O.AnimationStep;
			if (const auto Cue = std::ranges::find(Cues, static_cast<int32>(O.AnimationStep), &FCue::Step); Cue != Cues.end())
			{
				C.PlaySoundAt(O, Cue->Sample, 200);
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				Begin(ObjectState::Flies, DevilFlies);
			}
		}
		ShowNow();
	}

	void FDevan::BeginToFly() const
	{
		constexpr int32 SeesWithin = 0x10000;
		Change(DevilFlies);
		O.AnimationStep = 0;
		Look(SeesWithin);
		O.Direction = O.X < C.Player(Victim()).X ? 1 : -1;
		Beside() = O.Direction * -64 * Pixel;
		Height() = static_cast<int32>(C.Random() & 0xf) * -4 * Pixel;
	}

	void FDevan::Fly() const
	{
		constexpr int32 FliesFor = 0x80;
		constexpr int32 WingSound = 0xb6;
		if (O.Counter == 0)
		{
			BeginToFly();
		}
		if (++O.Counter % 5 == 0)
		{
			++O.AnimationStep;
			if (O.AnimationStep == 1)
			{
				C.PlaySoundAt(O, WingSound, 200);
			}
			if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				O.AnimationStep = 0;
			}
		}
		if (O.Counter < FliesFor)
		{
			const FPlayer& P = C.Player(Victim());
			const int32 Left = FliesFor + 1 - O.Counter;
			const int32 X = std::clamp((Beside() - O.X + P.X) / Left, -3 * Pixel, 3 * Pixel);
			const int32 Y = std::clamp((P.Y + Height() - O.Y) / Left, -2 * Pixel, 2 * Pixel);
			O.SpeedX = (X * 3 + O.SpeedX) / 4;
			O.SpeedY = (Y * 3 + O.SpeedY) / 4;
			O.X += O.SpeedX;
			O.Y += O.SpeedY;
			if (O.X < P.X - 32 * Pixel)
			{
				O.Direction = 1;
			}
			else if (O.X > P.X + 32 * Pixel)
			{
				O.Direction = -1;
			}
		}
		else
		{
			Begin(Spits, DevilSpits);
		}
		ShowNow();
	}

	void FDevan::Spit() const
	{
		if (++O.Counter > 5)
		{
			O.Counter = 0;
			++O.AnimationStep;
			if (O.AnimationStep == 6)
			{
				C.PlaySoundAt(O, 0xb5, 200);
			}
			if (O.AnimationStep == 9)
			{
				if (FObject* const Shot = AddShot(DevilFire, 0x23))
				{
					Shot->SpeedX = (C.World.Difficulty + 2) * O.Direction * Pixel;
					Shot->SpeedY = (C.World.Difficulty + 2) * Pixel;
				}
			}
			else if (O.AnimationStep >= C.FrameCount(O.Animation))
			{
				Begin(ObjectState::Flies, DevilFlies);
			}
		}
		ShowNow();
	}

	void FDevan::Die() const
	{
		constexpr int32 LiesUntil = 0x1a4;
		if (O.Animation == C.AnimationOf(AnimationSet::DevilDevan, DevilFlies))
		{
			Phase() = Writhes;
			ChangeTo(C, O, AnimationSet::DevilDevan, DevilDies);
			O.SpeedY = 0;
			O.SpeedX = 0;
			Time() = 0;
			LastWords() = HomeParameter(C, O, 0);
		}
		if (Time() == 0)
		{
			TellAll(C, LastWords(), LastWordsTime);
		}
		if (IsCutShort(C, Time(), BossEnd::CanBeCutSoon))
		{
			// Firing means to shorten the time to the level's end, but sets the wrong counter: only his end goes faster.
			O.Counter = BossEnd::AfterCut;
		}
		EndLevelAfter(C, Time());
		++Time();
		if (Phase() == Drops)
		{
			O.SpeedY = std::min(O.SpeedY + C.S.Gravity, 7 * Pixel);
			O.Y += O.SpeedY;
			if (C.TestPoint(O.X, O.Y + FeetOf(C, O)) != 0)
			{
				Phase() = Lies;
				O.Counter = 0;
				Change(HitsGround);
				O.SpeedX = 0;
				O.SpeedY = 0;
				C.PlaySoundAt(O, 0xb7);
			}
		}
		if (AnimateAfter(C, O, 6))
		{
			switch (Phase())
			{
			case Writhes:
				C.PlaySoundAt(O, 0xc0);
				Phase() = Drops;
				Change(FallsDown);
				break;
			case Drops:
				break;
			case Lies:
				Change(LiesStill);
				Phase() = Time() > LiesUntil ? Fades : Lies;
				break;
			case Fades:
				Phase() = LastPart;
				Change(Dissolves);
				break;
			default:
				O.Animation = 0;
				O.Frame = 0;
				break;
			}
			O.AnimationStep = 0;
		}
		if (O.Animation != 0)
		{
			ShowNow();
		}
	}
}
