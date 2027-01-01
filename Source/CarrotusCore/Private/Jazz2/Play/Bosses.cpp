#include "Jazz2/Play/Bosses.h"

namespace Carrotus::Jazz2
{
	namespace
	{
		template <typename TDo>
		void EachPlayer(FStepContext& C, const TDo& Do)
		{
			for (FPlayer& P : C.S.Players)
			{
				if (P.bPlays)
				{
					Do(P);
				}
			}
		}
	}

	bool IsBossCalled(const FStepContext& C)
	{
		return std::ranges::any_of(C.S.Players, [](const FPlayer& P) { return P.bPlays && P.BossSong != 0; });
	}

	void TellAll(FStepContext& C, int32 Text, int32 Time)
	{
		EachPlayer(C, [Text, Time](FPlayer& P)
		{
			FMessage& Message = MessageOf(P, FMessage::Text);
			Message.Kind = FMessage::Text;
			Message.Time = -Time;
			Message.Number = Text;
		});
	}

	int32 HomeParameter(const FStepContext& C, const FObject& O, int32 Shift, int32 Bits)
	{
		return C.EventParameter(TileOf(O.HomeX), TileOf(O.HomeY), Shift, Bits);
	}

	void ShowStrength(FStepContext& C, int32 Index)
	{
		EachPlayer(C, [Index](FPlayer& P) { P.Boss = Index; });
	}

	void EndStrength(FStepContext& C)
	{
		EachPlayer(C, [](FPlayer& P)
		{
			if (P.Boss > 0)
			{
				P.Boss = FPlayer::BossBeaten;
			}
		});
	}

	void TellStrength(FStepContext& C, int32 Index)
	{
		if (C.Object(Index).State == BossState::IsOver)
		{
			EndStrength(C);
		}
		else
		{
			ShowStrength(C, Index);
		}
	}

	void LookAtBoss(FStepContext& C, const FObject& O)
	{
		EachPlayer(C, [&O](FPlayer& P)
		{
			P.CameraTravel = 1;
			P.CameraTravelX = O.X;
			P.CameraTravelY = O.Y;
		});
	}

	bool IsCutShort(const FStepContext& C, int32 Time, int32 From)
	{
		constexpr int32 JustFired = 0x47;
		return Time >= From && Time < BossEnd::AfterCut && std::ranges::any_of(C.S.Players, [](const FPlayer& P) { return P.bPlays && P.SinceFire < JustFired; });
	}

	void EndLevelAfter(FStepContext& C, int32 Time, ELevelEnd End)
	{
		if (Time > BossEnd::LevelEnds && C.S.LevelEnd == ELevelEnd::NotYet)
		{
			EndLevel(C.S, End, EDestination::Next);
		}
	}

	void StepBossEnd(FStepContext& C, FObject& O, int32 CutFrom, ELevelEnd End)
	{
		if (IsCutShort(C, O.Counter, CutFrom))
		{
			O.Counter = BossEnd::AfterCut;
		}
		EndLevelAfter(C, O.Counter, End);
		++O.Counter;
	}

	void StepLastWords(FStepContext& C, FObject& O, int32 CutFrom)
	{
		if (O.Counter == 0)
		{
			TellAll(C, HomeParameter(C, O, 0), LastWordsTime);
		}
		StepBossEnd(C, O, CutFrom);
	}

	void BurnHereAndThere(FStepContext& C, const FObject& O)
	{
		const auto GoOff = [&](int32 Effect, int32 Sample)
		{
			const auto Scatter = [&C] { return (static_cast<int32>(C.Random() & 0x7fff) - 0x3fff) * 0x80; };
			const int32 Y = O.Y + Scatter();
			const int32 X = O.X + Scatter();
			AddEffect(C, X, Y, C.AnimationOf(AnimationSet::Ammo, Effect));
			if ((C.Random() & 1) != 0)
			{
				C.PlaySoundAt(O, Sample, static_cast<int32>(C.Random() & 0x1f) + 0x40);
			}
		};
		switch (C.Random() & 0xf)
		{
		case 0:
			GoOff(3, 0x08);
			break;
		case 2:
		case 5:
			GoOff(4, 0x61);
			break;
		case 7:
			GoOff(5, 0x60);
			break;
		default:
			break;
		}
	}
}
