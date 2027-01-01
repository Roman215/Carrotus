#include "Jazz1/Menus/BonusSums.h"
#include "Jazz1/Menus/MessageBoxes.h"
#include "Scripts.h"
#include "Shell/SettingTurns.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		/** A level that names this one next is an episode's last. */
		constexpr uint8 NoLevel = 99;

		bool IsLastLevel(const FPlayState& Play)
		{
			return Play.NextLevel == NoLevel && Play.NextWorld == NoLevel;
		}

		FComingLevel::EKind KindAfter(ELevelExit Exit)
		{
			using EKind = FComingLevel::EKind;
			return Exit == ELevelExit::Warped ? EKind::Secret : Exit == ELevelExit::Skipped ? EKind::AfterSkipped : EKind::Next;
		}

		/** Between levels there is no music but a scene's own. */
		TScript<bool> TellStory(FShellParts& Shell, std::string Name)
		{
			const bool bSaidYes = co_await ShowScene(Shell, std::move(Name));
			Shell.EndMusic();
			co_return bSaidYes;
		}

		void GoToNext(FShellParts& Shell)
		{
			Shell.Game.Level = Shell.Play.NextLevel;
			Shell.Game.World = Shell.Play.NextWorld;
		}

		template <typename TIs>
		std::optional<int32> FindPlayer(const FPlayState& Play, TIs Is)
		{
			for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
			{
				if (Is(Play.Of(Player).Player))
				{
					return Player;
				}
			}
			return std::nullopt;
		}

		/** With several it is so when the last of them has none left. */
		bool IsOutOfLives(const FPlayState& Play)
		{
			return FindPlayer(Play, [](const FPlayer& Player) { return Player.Lives < 0; }).has_value();
		}

		/** A stage was lost, not given up: the original goes on, the port offers it once more. */
		TScript<bool> AskToTryAgain(FShellParts& Shell)
		{
			const EBonusEnd End = Shell.Bonus->State.End;
			if (!Shell.Rules().bRetryBonusStages || (End != EBonusEnd::TimeUp && End != EBonusEnd::TookExit))
			{
				co_return false;
			}
			Shell.ShowWindows();
			const std::optional<bool> Answer = co_await AskYesNo(Shell.Menus, "try again?");
			co_return Answer.value_or(false);
		}

		/** Whoever earned it plays it, and wins a life for all. */
		TScript<> PlayEarnedStage(FShellParts& Shell)
		{
			FPlayState& Play = Shell.Play;
			const std::optional<int32> Earner = FindPlayer(Play, [](const FPlayer& Player) { return Player.bBonusStage; });
			do
			{
				co_await PlayBonusStage(Shell, Shell.Game.BonusStage, Earner.value_or(0));
			} while (co_await AskToTryAgain(Shell));
			if (Shell.Bonus->State.End == EBonusEnd::Won)
			{
				for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
				{
					FPlayer& Winner = Play.Of(Player).Player;
					Winner.Lives = static_cast<int16>(Winner.Lives + (Winner.bOut ? 0 : 1));
				}
				++Shell.Game.BonusStage;
				co_await TellStory(Shell, "BONUS");
			}
		}

		/** The last level of the first game's own story is done. */
		TScript<> TellEnding(FShellParts& Shell)
		{
			if (Shell.Game.bCheated)
			{
				co_await TellStory(Shell, "CHEAT");
			}
			else
			{
				KeepFinished(Shell.Host, &FFinishedGames::bFirstGame);
			}
			co_await TellStory(Shell, "ENDE1");
			if (!Shell.Folder.Has("LEVEL0.004") && !Shell.Folder.Has("LEVEL0.010"))
			{
				co_await TellStory(Shell, "ORDER");
			}
		}

		/** Out of lives: with a new player the level begins again. */
		TScript<bool> AskToContinue(FShellParts& Shell)
		{
			const bool bContinues = co_await TellStory(Shell, "CONTINUE");
			if (bContinues)
			{
				ResetPlayers(Shell.Play);
				Shell.Game.bCheated = false;
				Shell.Game.WorldBefore = Shell.Game.World;
			}
			co_return bContinues;
		}
	}

	TScript<bool> RunLevels(FShellParts& Shell)
	{
		constexpr int32 LastWorld = 0x12;

		FGameCourse& Game = Shell.Game;
		FPlayState& Play = Shell.Play;
		ELevelExit Exit = ELevelExit::Lost;
		Shell.bLoadsAtOnce = Game.bOneLevel;
		for (bool bGoesOn = true; bGoesOn;)
		{
			if (!Shell.bLoadsAtOnce)
			{
				co_await TellStory(Shell, Shell.SceneBefore);
			}
			co_await PlayLevel(Shell, KindAfter(Exit));
			Exit = Play.Exit;
			if (Game.bOneLevel)
			{
				if (IsOutOfLives(Play))
				{
					ResetPlayers(Play);
				}
				bGoesOn = Exit == ELevelExit::Lost;
				Shell.bLoadsAtOnce = bGoesOn;
				continue;
			}
			bGoesOn = Exit != ELevelExit::Quit && !IsLastLevel(Play);
			if (IsOutOfLives(Play))
			{
				bGoesOn = co_await AskToContinue(Shell);
				Exit = ELevelExit::Lost;
			}
			else if (Exit == ELevelExit::Finished)
			{
				Game.WorldBefore = Game.World;
				GoToNext(Shell);
				co_await TellStory(Shell, Shell.Level->World.Level.SceneAfter);
			}
			else if (Exit == ELevelExit::Warped || Exit == ELevelExit::Skipped)
			{
				GoToNext(Shell);
				Game.WorldBefore = Game.World;
			}
			else if (Exit == ELevelExit::BonusStage)
			{
				co_await TellStory(Shell, Shell.Level->World.Level.SceneAfter);
				co_await PlayEarnedStage(Shell);
				Game.WorldBefore = Game.World;
				GoToNext(Shell);
			}
			else if (Exit == ELevelExit::Lost)
			{
				// Another game was loaded. The original takes the level it was loaded in for the one before, and ends after a last one.
				bGoesOn = bGoesOn || Shell.Rules().bLoadsInLastLevel || Shell.Rules().bWholeSaves;
			}
		}
		if (Game.bOneLevel)
		{
			co_return true;
		}
		if (Exit == ELevelExit::Finished && Game.WorldBefore == LastWorld && IsLastLevel(Play))
		{
			co_await TellEnding(Shell);
		}
		else if (Exit != ELevelExit::Quit && IsOutOfLives(Play))
		{
			co_await TellStory(Shell, "DEAD");
		}
		co_return Exit == ELevelExit::Quit;
	}

	TScript<> RunBonusEpisode(FShellParts& Shell)
	{
		constexpr int32 StageCount = 61;

		FBonusSums Sums;
		bool bGivenUp = false;
		int32 Player = 0;
		for (int32 Stage = 0; Stage < StageCount && !bGivenUp;)
		{
			if (!HasBonusStage(Shell.Folder, Stage))
			{
				++Stage;
				continue;
			}
			co_await PlayBonusStage(Shell, Stage, Player);
			// Several take turns.
			Player = (Player + 1) % Shell.Game.Party.Count;
			const FBonusState& State = Shell.Bonus->State;
			bGivenUp = State.End == EBonusEnd::GivenUp;
			if (State.End == EBonusEnd::Won)
			{
				++Stage;
				++Sums.Stages;
				Sums.Gems += State.Gems;
				Sums.Seconds += State.SecondsLeft;
			}
		}
		Shell.ShowMenus();
		Shell.TakeMenuSounds();
		co_await ShowBonusSums(Shell.Menus, Sums);
	}
}
