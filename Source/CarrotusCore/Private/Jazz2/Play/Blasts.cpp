#include "Jazz2/Play/Objects.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>
#include <cmath>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr int32 HurtsWithin = 0x900;

		struct FAway
		{
			int32 X;
			int32 Y;
			/** In pixels. */
			int32 Square;
		};

		FAway AwayFrom(int32 BlastX, int32 BlastY, int32 X, int32 Y)
		{
			const int32 AcrossX = BlastX - X;
			const int32 DownY = BlastY - Y;
			const int32 Across = AcrossX / Pixel;
			const int32 Down = DownY / Pixel;
			return {AcrossX, DownY, Wrapped(static_cast<int64>(Across) * Across + static_cast<int64>(Down) * Down)};
		}

		FAway AwayFrom(const FObject& Blast, int32 X, int32 Y)
		{
			return AwayFrom(Blast.X, Blast.Y, X, Y);
		}

		bool IsMadeByPlayer(const FObject& O)
		{
			return O.Maker >= ObjectMaker::FirstPlayer;
		}

		/** Who has just been hurt does no harm. */
		bool IsHarmless(FStepContext& C, const FObject& Blast)
		{
			return IsMadeByPlayer(Blast) && C.Player(Blast.Maker - ObjectMaker::FirstPlayer).Blinking != 0;
		}

		bool ArePlayersFoes(const FStepContext& C)
		{
			const EGameMode Mode = C.World.Mode;
			return Mode == EGameMode::Battle || Mode == EGameMode::TreasureHunt || Mode == EGameMode::CaptureTheFlag;
		}

		/** By is whom the hurt player hears of. */
		void ThrowBack(FStepContext& C, const FObject& Blast, int32 Index, int32 Reach, int32 By)
		{
			constexpr int32 MostX = 8 * Pixel;
			constexpr int32 MostY = 12 * Pixel;
			FPlayer& P = C.Player(Index);
			const FAway Away = AwayFrom(Blast, P.X, P.Y);
			if (Away.Square >= Reach)
			{
				return;
			}
			P.SpeedX = -std::clamp(Away.X / 2, -MostX, MostX);
			P.SpeedY = -std::clamp(Away.Y / 2, -MostY, MostY);
			const bool bHurts = IsMadeByPlayer(Blast) && C.World.Mode != EGameMode::Race && C.World.Mode != EGameMode::Cooperative;
			if (Away.Square < HurtsWithin && bHurts && MakerOf(Index) != Blast.Maker)
			{
				HurtPlayer(C, Index, By);
			}
			P.Helpless = 0x1e;
			P.IdleTime = 0;
			P.Spring = 0;
		}
	}

	void LetBlastBeFelt(FStepContext& C, int32 X, int32 Y, int32 Reach)
	{
		constexpr int32 TwiceAsFar = 4;
		for (std::size_t Each = 0; Each < MostPlayers; ++Each)
		{
			const FPlayer& P = C.S.Players[Each];
			const int32 Square = AwayFrom(X, Y, P.X, P.Y).Square;
			if (P.bPlays && Square >= 0 && Square < Reach * TwiceAsFar)
			{
				const float Far = std::sqrt(static_cast<float>(Square) / static_cast<float>(Reach * TwiceAsFar));
				C.Out.Blast[Each] = std::max(C.Out.Blast[Each], 1.0f - Far);
			}
		}
	}

	void BlastPlayers(FStepContext& C, int32 Index, int32 Reach)
	{
		const FObject& Blast = C.Object(Index);
		LetBlastBeFelt(C, Blast.X, Blast.Y, Reach);
		if (IsHarmless(C, Blast))
		{
			return;
		}
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			const FPlayer& P = C.Player(Each);
			if (P.bPlays && (P.Blinking == 0 || !ArePlayersFoes(C)))
			{
				ThrowBack(C, Blast, Each, Reach, Blast.Maker);
			}
		}
	}

	bool BlastHurts(const FStepContext& C, int32 By, int32 Player)
	{
		const FPlayer& Maker = C.S.Players[static_cast<std::size_t>(By)];
		const FPlayer& P = C.S.Players[static_cast<std::size_t>(Player)];
		return By != Player && P.bPlays && P.Blinking == 0 && Maker.Blinking == 0 && ArePlayersFoes(C) &&
			(C.World.Mode != EGameMode::CaptureTheFlag || Maker.Team != P.Team);
	}

	void BlastAll(FStepContext& C, int32 Index, int32 Reach)
	{
		constexpr int32 Most = 6 * Pixel;
		constexpr int32 TntStrength = 4;
		const FObject& Blast = C.Object(Index);
		LetBlastBeFelt(C, Blast.X, Blast.Y, Reach);
		if (IsHarmless(C, Blast))
		{
			return;
		}
		C.Out.Blasts.push_back({Blast.X, Blast.Y, Reach, Blast.Maker});
		for (int32 Each = 0; Each < MostPlayers; ++Each)
		{
			const FPlayer& P = C.Player(Each);
			const bool bFriend = C.World.Mode == EGameMode::CaptureTheFlag && IsMadeByPlayer(Blast) &&
				C.Player(Blast.Maker - ObjectMaker::FirstPlayer).Team == P.Team;
			if (P.bPlays && (P.Blinking == 0 ? !bFriend : !ArePlayersFoes(C)))
			{
				ThrowBack(C, Blast, Each, Reach, 0);
			}
		}
		// Of other explosives only the nearest goes off with it.
		FNearest NextTnt{0, Reach};
		for (int32 Each = 1; Each < C.S.ObjectEnd; ++Each)
		{
			FObject& O = C.Object(Each);
			if (O.Behaviour == EBehaviour::None || (O.Traits & ObjectTrait::Blastproof) != 0)
			{
				continue;
			}
			const FAway Away = AwayFrom(Blast, O.X, O.Y);
			if (Away.Square >= Reach)
			{
				continue;
			}
			O.SpeedX = -std::clamp(Away.X / 2, -Most, Most);
			O.SpeedY = -std::clamp(Away.Y / 2, -Most, Most);
			if (O.Number != Thing::Tnt)
			{
				HitObject(C, Each, {.Maker = Blast.Maker, .Strength = BlastStrength(Away.Square, Reach), .bTnt = true});
			}
			else if (Away.Square < NextTnt.Distance)
			{
				NextTnt = {Each, Away.Square};
			}
		}
		if (NextTnt.Index != 0)
		{
			HitObject(C, NextTnt.Index, {.Maker = Blast.Maker, .Strength = TntStrength, .bTnt = true});
		}
	}
}
