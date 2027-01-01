#include "Jazz1/Play/LevelEnd.h"

#include <algorithm>
#include <cstdlib>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int16 PerfectPoints = 1000;
		constexpr uint8 LeavesAfterSums = 0x28;
		constexpr uint16 FadeLength = 0x1f;

		void GiveAll(FPlayState& S, uint32 Points)
		{
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				S.Of(Index).Player.Score += Points;
			}
		}

		bool HasBonusStage(const FPlayState& S)
		{
			bool bHas = false;
			for (int32 Index = 0; Index < S.PlayerCount; ++Index)
			{
				bHas = bHas || S.Of(Index).Player.bBonusStage;
			}
			return bHas;
		}

		/** Ten at a time while there is much, then one by one; true if there was anything. */
		bool PourPoints(FPlayState& S, int16& Points)
		{
			if (Points <= 0)
			{
				return false;
			}
			const int16 Some = Points < 0x33 ? 1 : 10;
			Points = static_cast<int16>(Points - Some);
			GiveAll(S, static_cast<uint32>(Some));
			return true;
		}

		bool CountPercent(int16& Shown, int16 Percent)
		{
			if (Shown >= Percent)
			{
				return false;
			}
			Shown = static_cast<int16>(Shown + (Shown < Percent - 5 ? 5 : 1));
			return true;
		}

		/** Whoever is too far away to see the sign, or between two lives, comes to where the level was finished. */
		void BringOthers(FPlayContext& C)
		{
			constexpr uint16 FadeToWarp = 7;
			constexpr int16 WaitToWarp = 6;
			const FPlayer& Finisher = C.S.Player;
			for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
			{
				FOwnState& Own = C.S.Of(Index);
				const bool bIsNear = std::abs(Own.Player.X - Finisher.X) < C.World.AwakeWidth / 2 && std::abs(Own.Player.Y - Finisher.Y) < C.World.AwakeHeight / 2;
				if (Index == C.S.Turn || Own.Player.bOut || (Own.IsStanding() && bIsNear))
				{
					continue;
				}
				Own.Player.Dying = 0;
				Own.Player.RespawnWait = 0;
				Own.Player.Health = Own.Player.Health > 0 ? Own.Player.Health : Own.Player.FullHealth;
				Own.WarpTo = {Finisher.X, Finisher.Y};
				Own.bWarps = true;
				Own.WarpWait = WaitToWarp;
				Own.Fade = {true, EFadeTo::Black, {}, 0, FadeToWarp};
			}
		}

		void Leave(FPlayContext& C)
		{
			C.S.End.Phase = EEndPhase::Counted;
			C.S.LeaveTime = LeavesAfterSums;
			C.S.Exit = HasBonusStage(C.S) ? ELevelExit::BonusStage : ELevelExit::Finished;
			C.FadeAllToBlack(FadeLength);
		}
	}

	void LeaveFor(FPlayContext& C, uint8 Level, uint8 World)
	{
		C.S.NextLevel = Level;
		C.S.NextWorld = World;
		C.S.Exit = ELevelExit::Warped;
		C.S.LeaveTime = 0x3c;
		C.FadeAllToBlack(7);
		C.S.WarpWait = 6;
	}

	void StartLevelEnd(FPlayContext& C, int32 CameraX, int32 CameraY)
	{
		FLevelEnd& End = C.S.End;
		End.Finisher = C.S.Turn;
		BringOthers(C);
		End.CameraX = static_cast<int16>(std::max(CameraX, 0));
		End.CameraY = static_cast<int16>(std::max(CameraY, 0));
		End.Phase = EEndPhase::Approach;
		End.Time = 0;
		End.ShownEnemies = 0;
		End.ShownItems = 0;

		const int16 Enemies = C.World.Level.Enemies[std::min<std::size_t>(static_cast<std::size_t>(C.S.Difficulty), 2)];
		const int16 Items = C.World.Level.Items;
		int16 Kills = 0;
		int16 Taken = 0;
		for (int32 Index = 0; Index < C.S.PlayerCount; ++Index)
		{
			Kills = static_cast<int16>(Kills + C.S.Of(Index).Player.Kills);
			Taken = static_cast<int16>(Taken + C.S.Of(Index).Player.Items);
		}
		End.EnemyPercent = static_cast<int16>(Enemies > 0 ? Kills * 100 / Enemies : 0);
		End.ItemPercent = static_cast<int16>(Items > 0 ? static_cast<int16>(Taken * 100) / Items : 0);
		End.PerfectBonus = 0;
		for (int16* const Percent : {&End.EnemyPercent, &End.ItemPercent})
		{
			if (*Percent > 99)
			{
				*Percent = 100;
				End.PerfectBonus = static_cast<int16>(End.PerfectBonus + PerfectPoints);
			}
		}
		End.TimeBonus = static_cast<int16>(C.S.SecondsLeft < 0x21d ? C.S.SecondsLeft / 60 * 100 : PerfectPoints);
	}

	void CountLevelEnd(FPlayContext& C)
	{
		FLevelEnd& End = C.S.End;
		++End.Time;
		if (++End.CountTime <= 2)
		{
			return;
		}
		End.CountTime = 0;
		bool bCounts = PourPoints(C.S, End.TimeBonus);
		bCounts = CountPercent(End.ShownEnemies, End.EnemyPercent) || bCounts;
		bCounts = CountPercent(End.ShownItems, End.ItemPercent) || bCounts;
		bCounts = PourPoints(C.S, End.PerfectBonus) || bCounts;
		if (bCounts)
		{
			C.PlaySound(C.World.Level.CountSound);
		}
		else if (End.Time > 0xb4)
		{
			Leave(C);
			C.PlaySound(HasBonusStage(C.S) ? C.World.Level.BonusSound : C.World.Level.EndSound);
		}
	}

	void FinishLevelEnd(FPlayContext& C)
	{
		FLevelEnd& End = C.S.End;
		for (int16* const Points : {&End.TimeBonus, &End.PerfectBonus})
		{
			if (*Points > 0)
			{
				GiveAll(C.S, static_cast<uint32>(*Points));
				*Points = 0;
			}
		}
		End.ShownEnemies = std::max(End.ShownEnemies, End.EnemyPercent);
		End.ShownItems = std::max(End.ShownItems, End.ItemPercent);
		Leave(C);
		if (HasBonusStage(C.S))
		{
			C.PlaySound(C.World.Level.BonusSound);
		}
		C.PlaySound(C.World.Level.EndSound);
	}
}
