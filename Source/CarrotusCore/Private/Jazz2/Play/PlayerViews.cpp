#include "Jazz2/Play/Game.h"
#include "Jazz2/Play/Players.h"

#include <algorithm>

/** What the original counted while it drew a player's view, so that it depends on what the view shows. */
namespace Carrotus::Jazz2
{
	namespace
	{
		/** Steps in which the picture closes about a player at the end of a level. */
		constexpr int32 ViewClosesFor = 50;

		/** The light about a player grows or fades towards what it is to be. Levels with water have none of their own. */
		void StepLight(const FPlayState& S, FPlayer& P)
		{
			constexpr int32 Daylight = 0x40;
			if (S.WaterLevel != FPlayState::NoWater)
			{
				P.LightNow = Daylight;
			}
			else if (P.bInFullLight)
			{
				P.LightNow = P.LightNow < Daylight ? P.LightNow + 2 : Daylight;
			}
			else if (P.LightNow != P.LightTarget)
			{
				P.LightNow += P.LightNow < P.LightTarget ? 1 : -1;
			}
		}

		void StepRacePanel(const FPlayState& S, FPlayer& P)
		{
			constexpr int32 StartWords = 420;
			if (S.Steps < StartWords)
			{
				return;
			}
			if (P.Laps < FPlayer::RaceLaps)
			{
				P.LapTimes[static_cast<std::size_t>(P.Laps)] = S.Steps - P.LapStart;
			}
			else if (P.Finished == 0)
			{
				P.Finished = 1;
			}
		}

		/** The score that is shown runs after the true one. */
		void StepShownScore(FPlayer& P)
		{
			const int32 Missing = P.Score - P.ScoreShown;
			P.ScoreShown = Missing > 50 ? P.ScoreShown + 50 : Missing > 10 ? P.ScoreShown + 10 : Missing > 2 ? P.ScoreShown + 2 : P.Score;
		}

		bool ShowsPanel(const FPlayWorld& World, const FPlayState& S, const FPlayer& P)
		{
			return P.DeathTime == 0 && (P.Lives >= 0 || World.Mode == EGameMode::Single) && S.LevelEndSteps < FPlayState::ScoreIsTold && P.Finished < FPlayer::LeavesLevel;
		}

		/** The number and the sign of a shield tremble while its player cannot be hurt. */
		void TrembleShield(FStepContext& C, FPlayer& P)
		{
			constexpr int32 Trembles = -140;
			constexpr int32 LastSeconds = 5;
			const bool bShown = P.ShieldTime > 0 && P.Shield != 0 && ((P.ShieldTime + 70) / 70 > LastSeconds || (C.S.Steps & 1) != 0);
			P.ShieldTrembles = {};
			if (bShown && P.Blinking < Trembles)
			{
				FRandomNumbers Luck = C.S.Random;
				P.ShieldTrembles[0] = static_cast<int32>(Luck.Next() & 3);
				P.ShieldTrembles[1] = static_cast<int32>(Luck.Next() & 0x7f);
			}
		}

		void StepPanel(FStepContext& C, FPlayer& P)
		{
			if (P.BossSong != 0 && P.Boss < 0)
			{
				--P.Boss;
			}
			PassMessages(C.World, P, C.S.Steps - P.PanelStep, false);
			P.PanelStep = C.S.Steps;
			if (AreFriends(C.World))
			{
				StepShownScore(P);
			}
			else if (C.World.Mode == EGameMode::Race)
			{
				StepRacePanel(C.S, P);
			}
			TrembleShield(C, P);
		}

		/** The one who has what it takes and had it first: a player, or a team where flags are taken; -1 for none. */
		int32 FindWinner(const FPlayWorld& World, const FPlayState& S)
		{
			const int32 Wanted = World.GemsToWin;
			if (World.Mode == EGameMode::CaptureTheFlag)
			{
				const auto [First, Second] = S.TeamScores;
				return First >= Wanted && First > Second ? 0 : Second >= Wanted ? 1 : -1;
			}
			int32 Winner = -1;
			for (int32 Index = 0; Index < MostPlayers; ++Index)
			{
				const FPlayer& P = S.Players[static_cast<std::size_t>(Index)];
				const int32 Has = World.Mode == EGameMode::Battle ? P.Laps : P.Gems[0];
				if (P.bPlays && Has >= Wanted && (Winner < 0 || P.LapStart < S.Players[static_cast<std::size_t>(Winner)].LapStart))
				{
					Winner = Index;
				}
			}
			return Winner;
		}

		void FinishOther(FPlayState& S, FPlayer& P)
		{
			P.Finished = 1;
			P.LapStart = S.Steps + 1;
		}

		void EndVersus(FPlayState& S)
		{
			if (S.LevelEndSteps == 0)
			{
				EndLevel(S, ELevelEnd::Finished, EDestination::Next);
			}
		}

		/** A race is over when all but one have finished it. True for who came in first. */
		bool StepRaceEnd(FPlayState& S, const FPlayer& P)
		{
			int32 Racing = 0;
			int32 Done = 0;
			bool bFirst = true;
			for (const FPlayer& Other : S.Players)
			{
				if (Other.bPlays)
				{
					++Racing;
					if (Other.Laps >= FPlayer::RaceLaps)
					{
						++Done;
						bFirst = bFirst && Other.LapStart >= P.LapStart;
					}
				}
			}
			if (Racing <= Done + 1)
			{
				EndVersus(S);
				for (FPlayer& Other : S.Players)
				{
					if (Other.bPlays && Other.Finished == 0)
					{
						FinishOther(S, Other);
					}
				}
			}
			return bFirst;
		}

		/** Battles and hunts are over at once for everybody. True for the winner and their team. */
		bool StepHuntEnd(FStepContext& C, int32 Index)
		{
			const bool bFlags = C.World.Mode == EGameMode::CaptureTheFlag;
			const int32 Winner = FindWinner(C.World, C.S);
			EndVersus(C.S);
			for (int32 Each = 0; Each < MostPlayers; ++Each)
			{
				// With flags the winner is a team, but its number spares the player of that number.
				FPlayer& Other = C.Player(Each);
				if (Other.bPlays && Other.Finished == 0 && Each != Winner)
				{
					FinishOther(C.S, Other);
					if (C.World.Mode != EGameMode::TreasureHunt)
					{
						Other.DeathTime = 0;
					}
					if (bFlags)
					{
						Other.Lives = -1;
					}
				}
			}
			return Winner == (bFlags ? C.Player(Index).Team : Index);
		}

		/** Who has finished stands on an empty stage: the winner to the end, the others until they fall. */
		void StepVersusEnd(FStepContext& C, int32 Index)
		{
			FPlayer& P = C.Player(Index);
			P.Direction = 1;
			if (P.Finished < FPlayer::LeavesLevel)
			{
				++P.ViewCloses;
				return;
			}
			P.ViewCloses = 0;
			const bool bRace = C.World.Mode == EGameMode::Race;
			if (!AreFriends(C.World) && (bRace ? StepRaceEnd(C.S, P) : StepHuntEnd(C, Index)))
			{
				C.S.LevelEndPlayer = Index;
			}
			else
			{
				P.Health = 0;
			}
		}

		/** Counts the gems at a level's end. The more there are, the longer it takes. */
		void CountGems(FStepContext& C, const FPlayer& P)
		{
			constexpr int32 WordsArrive = 0x28;
			constexpr int32 WordsLeave = 0x3f74;
			constexpr int32 TickSound = 0x8a;
			const int32 Counted = C.S.LevelEndSteps - WordsArrive;
			const int32 Red = P.Gems[0] - 5 * (P.Gems[1] + 2 * P.Gems[2]);
			if (Counted > 0 && std::max({Red, P.Gems[1], P.Gems[2]}) <= Counted)
			{
				C.S.LevelEndSteps = std::max(C.S.LevelEndSteps, WordsLeave);
				return;
			}
			if (C.S.GemTicks == 0)
			{
				C.PlaySoundAt(0, 0, TickSound);
			}
			C.S.GemTicks = (C.S.GemTicks + 1) & 3;
		}

		/**
		 * The count of the last bow is a number of 8 bits, so that after eleven seconds it stands below 0 and what lies before the
		 * animation shows: the set's others, and for the player loaded first the letters, whose list is filled up to a multiple of four.
		 */
		int32 BowFrame(const FStepContext& C, int32 Animation, int32 Step)
		{
			const FAnimationBank& Bank = C.World.Bank;
			const int32 First = Bank.Animation(Animation).FirstFrame;
			const int32 Frame = First + Step;
			if (Step >= 0 || (Frame >= 0 && Bank.Frame(Frame).LoadedSet == Bank.Frame(First).LoadedSet))
			{
				return C.FrameAt(Animation, Step);
			}
			const FLoadedAnimation& Letters = Bank.Animation(Bank.First(AnimationSet::Font));
			const int32 Before = Frame + (-(Letters.EndOfSet - Letters.FirstFrame) & 3);
			const bool bFollowsLetters = Bank.Frame(Letters.EndOfSet).LoadedSet == Bank.Frame(First).LoadedSet;
			return bFollowsLetters && Before >= Letters.FirstFrame && Before < Letters.EndOfSet ? Before : 0;
		}

		/** The pictures of the last bow go by the count, not by the players' own time. */
		void ShowBows(FStepContext& C)
		{
			constexpr int32 StepsPerFrame = 6;
			for (int32 Index = 0; Index < C.World.PlayerCount; ++Index)
			{
				FPlayer& P = C.Player(Index);
				const int32 Count = C.FrameCount(P.Animation);
				P.AnimationStep = static_cast<int8>((C.S.LevelEndSteps - FPlayState::ScoreIsTold) / StepsPerFrame);
				if (P.AnimationStep >= Count)
				{
					P.AnimationHolds = 0;
					P.AnimationStep = static_cast<int8>(Count - 1);
				}
				P.Frame = BowFrame(C, P.Animation, P.AnimationStep);
				P.Direction = 1;
			}
		}

		/** The end of a level that friends have finished: the gems, the closing picture and the bow. */
		void StepScore(FStepContext& C, FPlayer& P)
		{
			constexpr int32 AllIsCounted = 0x4028;
			constexpr int32 SideLevelCounted = FPlayState::ScoreIsTold - ViewClosesFor;
			int32& Steps = C.S.LevelEndSteps;
			if (C.World.bSideLevel && Steps < SideLevelCounted)
			{
				Steps = SideLevelCounted;
			}
			else if (Steps < AllIsCounted)
			{
				CountGems(C, P);
				return;
			}
			if (P.ViewCloses < ViewClosesFor && Steps < FPlayState::ScoreIsTold)
			{
				++P.ViewCloses;
				P.Direction = 1;
				return;
			}
			P.ViewCloses = 0;
			Steps = std::max(Steps, FPlayState::ScoreIsTold);
			ShowBows(C);
		}
	}

	void WaitBehind(const FPlayWorld& World, FPlayState& State)
	{
		for (FPlayer& P : State.Players)
		{
			if (!P.bPlays || !ShowsPanel(World, State, P))
			{
				continue;
			}
			PassMessages(World, P, State.Steps - P.PanelStep + 1, true);
			P.PanelStep = State.Steps;
			if (AreFriends(World))
			{
				StepShownScore(P);
			}
		}
	}

	void ComeBack(FPlayState& State, int32 Steps)
	{
		for (FPlayer& P : State.Players)
		{
			P.PanelStep -= Steps;
		}
	}

	void StepView(FStepContext& C, int32 Index)
	{
		FPlayer& P = C.Player(Index);
		P.DeathShown = P.DeathTime;
		if (P.DeathTime != 0)
		{
			P.DeathTime = std::max(P.DeathTime - 1, 0);
			P.SpeedX = 0;
			P.SpeedY = 0;
		}
		else if (P.Lives >= 0 || C.World.Mode == EGameMode::Single)
		{
			if (ShowsPanel(C.World, C.S, P))
			{
				SeeParticles(C, P);
				StepLight(C.S, P);
				StepPanel(C, P);
			}
			if (P.Finished != 0)
			{
				StepVersusEnd(C, Index);
			}
		}
		if (AreFriends(C.World) && C.S.LevelEndSteps != 0)
		{
			StepScore(C, P);
		}
	}
}
