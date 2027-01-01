#include "Episodes/EpisodeWays.h"
#include "GameScripts.h"
#include "Guests/FirstThings.h"
#include "Guests/Planets.h"
#include "Jazz2/Play/StepContext.h"
#include "Shell/PartyControls.h"
#include "Shell/SettingTurns.h"
#include "StageView.h"

#include <algorithm>
#include <utility>

namespace Carrotus::Jazz2
{
	namespace
	{
		FGameCourse CourseOf(std::string Level, int32 Difficulty, EGameMode Mode)
		{
			FGameCourse Course;
			Course.Now.Level = std::move(Level);
			Course.Now.Difficulty = Difficulty;
			Course.Now.Mode = Mode;
			return Course;
		}

		/** As the level was when the game was saved, but for its sounds, which were not. The first game's things begin anew where they are others by now. */
		bool TakeSaved(FPlayState& State, const std::shared_ptr<const FPlayState>& Saved)
		{
			if (!Saved || Saved->Events.size() != State.Events.size() || Saved->Groups.size() < State.Groups.size() || Saved->TileCycles.size() != State.TileCycles.size())
			{
				return false;
			}
			const auto Sounds = State.Sounds;
			const int32 LastVoice = State.LastVoice;
			Guests::FFirstPlay First = std::move(State.First);
			State = *Saved;
			if (State.First.Mark != First.Mark)
			{
				State.First = std::move(First);
			}
			State.Sounds = Sounds;
			State.LastVoice = LastVoice;
			return true;
		}

		std::vector<FEntrant> EntrantsOf(const FGameCourse& Course)
		{
			std::vector<FEntrant> Entrants;
			for (std::size_t Index = 0; Index < Course.Now.Players.size(); ++Index)
			{
				const FSavedLevel::FKeptPlayer& Who = Course.Now.Players[Index];
				Entrants.push_back({Who.Character, Who.Colours, Index < Course.Players.size() ? &Course.Players[Index] : nullptr});
			}
			return Entrants;
		}

		/** One who has come to play like another rabbit since the game was saved is only that rabbit in it. */
		void DressEntrants(FPlaySetup& Setup, const FSavedLevel& Now, FOwnCharacters& Own)
		{
			for (std::size_t Index = 0; Index < std::min(Now.Own.size(), Now.Players.size()); ++Index)
			{
				const std::shared_ptr<const FLook> Look = Own.LookOf(Own.NumberOf(Now.Own[Index]));
				Setup.Looks[Index] = Look != nullptr && Look->Character == Now.Players[Index].Character ? Look : nullptr;
			}
		}

		/** What was going on in a level means nothing in it once it has been changed. */
		void ForgetOther(FGameCourse& Course, uint32 LevelSum)
		{
			FSavedLevel& Now = Course.Now;
			const auto IsOther = [LevelSum](uint32 Sum) { return Sum != 0 && Sum != LevelSum; };
			if (Course.bGoesOn && IsOther(Now.LevelSum))
			{
				Now.Play.reset();
			}
			if (Now.LeftLevel.empty() && IsOther(Now.LeftSum))
			{
				Now.Left.reset();
			}
		}

		void BeginCourse(FLevelInPlay& Level, FGameCourse& Course)
		{
			ForgetOther(Course, Level.World.Level.Checksum);
			FPlayState& State = Level.State;
			if (Course.bReturns && Course.Now.Left)
			{
				std::ranges::copy(Course.Players, State.Players.begin());
				ReturnToLevel(Level.World, State, *Course.Now.Left);
				return;
			}
			BeginLevel(Level.World, State, EntrantsOf(Course));
			if (!Course.bGoesOn || TakeSaved(State, Course.Now.Play))
			{
				SettlePlayers(Level.World, State);
				return;
			}
			Course.Players.assign(State.Players.begin(), State.Players.begin() + static_cast<std::ptrdiff_t>(Course.Now.Players.size()));
			for (std::size_t Index = 0; Index < Course.Players.size(); ++Index)
			{
				const FSavedLevel::FKeptPlayer& Kept = Course.Now.Players[Index];
				FPlayer& Player = Course.Players[Index];
				Player.Score = Kept.Score;
				Player.Lives = Kept.Lives;
				Player.Ammo = Kept.Ammo;
				Player.PowerUp = Kept.PowerUp;
			}
			BeginLevel(Level.World, State, EntrantsOf(Course));
		}

		/** What the player sees a second after a level's beginning, by when all is in its place, but in the light it only reaches later. */
		FColouredPicture ViewOfBeginning(FLevelInPlay& Level)
		{
			constexpr int32 StepsUntil = 70;
			FPlayState State = Level.State;
			FPlayOutput Output;
			constexpr std::array<FPlayerInput, MostPlayers> NoKeys{};
			for (int32 Step = 0; Step < StepsUntil; ++Step)
			{
				StepGame(Level.World, State, Output, NoKeys);
			}
			for (FPlayer& Player : State.Players)
			{
				Player.LightNow = Player.LightTarget;
			}
			// Without a panel there is nothing beside it.
			const int32 BesidePanel = std::exchange(Level.World.ViewBelow, 0);
			Level.Picture.FitPanel({});
			Level.Picture.BeginLight({State.Players[0].LightNow, State.Players[1].LightNow});
			Level.Picture.Step(State, Output);
			FColouredPicture View = TakeStageView(Level.World, Level.Picture, State.Players[0].X / Pixel);
			Level.Picture.BeginAnew();
			Level.World.ViewBelow = BesidePanel;
			return View;
		}

		/** The player can come back to it from the menus, which have a picture of how it begins. */
		void KeepStage(FGameParts& Game, const FSavedLevel& Now)
		{
			const bool bIsOfEpisode = (Now.Mode == EGameMode::Single || Now.Mode == EGameMode::Cooperative) && !Now.Episode.empty() && !Episodes::IsOwn(Now.Episode);
			if (!bIsOfEpisode || Game.bShowsRecording)
			{
				return;
			}
			Game.Kept.KeepSeen({Now.Episode, Now.Level, Now.LeftLevel});
			// A saved game goes on somewhere else.
			const bool bIsAtBeginning = Game.Level->State.Steps == 0;
			if (bIsAtBeginning && !Game.Kept.ViewOf(Now.Level))
			{
				Game.Kept.KeepView(Now.Level, ViewOfBeginning(*Game.Level));
				Game.FitLevel();
			}
		}

		/** A saved game does not tell what its players hold in their hands: what they chose the last time counts. */
		void FindControls(const IShellHost& Host, FGameCourse& Course)
		{
			if (Course.Controls.size() < Course.Now.Players.size())
			{
				Course.Controls = ControlsOf(Host.Settings().SecondGame, Host, static_cast<int32>(Course.Now.Players.size()));
			}
		}

		bool BeginsWith(std::string_view File, std::string_view Beginning)
		{
			return LevelKey(File).starts_with(Beginning);
		}

		/** An episode is finished: the next one, unless there is none or it only leads to all levels. Nothing where the game ends with the high scores. */
		TScript<std::optional<EAfterLevels>> BeginNextEpisode(FGameParts& Game, FGameCourse& Course)
		{
			const std::vector<FEpisode> Episodes = ReadEpisodes(Game.Files, Game.Kept);
			auto Next = std::ranges::find(Episodes, LevelKey(Course.Now.Episode), [](const FEpisode& Episode) { return LevelKey(Episode.File); });
			Next += Next == Episodes.end() ? 0 : 1;
			if (Next == Episodes.end() || Next->bIsHome)
			{
				Course.Now.Level.clear();
				co_return std::nullopt;
			}
			Course.Now.Episode = Next->File;
			Course.Now.Level = Next->Content.FirstLevel;
			const bool bGoesOn = co_await ShowNextEpisode(Game, Next->Content.Picture);
			co_return bGoesOn ? std::nullopt : std::optional(EAfterLevels::MainMenu);
		}

		/** Where the way leads from a level that is done: the course has the next level, or none where the game is over. */
		TScript<std::optional<EAfterLevels>> GoOn(FGameParts& Game, FGameCourse& Course)
		{
			const FLevelInPlay& Level = *Game.Level;
			const FLevelFile& File = Level.World.Level;
			FSavedLevel& Now = Course.Now;
			Course.Players.assign(Level.State.Players.begin(), Level.State.Players.begin() + static_cast<std::ptrdiff_t>(Now.Players.size()));
			Course.bReturns = Level.State.Destination == EDestination::Back;
			switch (Level.State.Destination)
			{
			case EDestination::Next:
				Now.Level = File.NextLevel;
				break;
			case EDestination::SecretLevel:
				Now.Level = File.SecretLevel;
				break;
			case EDestination::SideLevel:
				if (Episodes::IsOwn(Now.Episode) && File.SecretLevel == File.NextLevel)
				{
					// There is no secret level to come back from.
					Now.Level = File.NextLevel;
					break;
				}
				Now.LeftLevel = std::exchange(Now.Level, File.SecretLevel);
				Now.Left = Level.Left;
				Now.LeftSum = File.Checksum;
				break;
			case EDestination::Back:
				Now.Level = std::exchange(Now.LeftLevel, {});
				break;
			default:
				break;
			}
			if (!BeginsWith(Now.Level, "end"))
			{
				co_return std::nullopt;
			}
			if (Game.Files.Tables.bIsForChristmas || Episodes::IsOwn(Now.Episode))
			{
				Now.Level.clear();
				co_return std::nullopt;
			}
			if (Level.World.IsVersus() || Now.Episode.empty())
			{
				co_return EAfterLevels::MainMenu;
			}
			Game.Kept.Finish(Now.Episode);
			if (BeginsWith(Now.Level, "ending"))
			{
				Now.Level.clear();
				if (Now.Cheats == 0)
				{
					KeepFinished(Game.Host, &FFinishedGames::bSecondGame);
				}
				co_await PlayFilm(Game, "ENDING");
				co_return std::nullopt;
			}
			co_return co_await BeginNextEpisode(Game, Course);
		}
	}

	namespace
	{
		bool IsInWorldOfLatest(const FGameParts& Game, const FSavedLevel& Coming)
		{
			const TResult<FLevelFile> Level = Game.Files.ReadLevel(Coming.Level);
			return Level && WorldOfTileset(Level->Tileset) == WorldOfTileset(Game.Level->World.Level.Tileset);
		}
	}

	FGameCourse FGameCourse::Of(const FNewGame& Game)
	{
		FGameCourse Course = CourseOf(Game.Level, Game.Difficulty, Game.Mode);
		Course.Now.Episode = Game.Episode;
		Course.Now.LeftLevel = Game.LeftLevel;
		Course.Now.GemsToWin = Game.Goal;
		for (const FNewGame::FEntrant& Player : Game.Players)
		{
			Course.Now.Players.push_back({.Character = Player.Who.Character, .Colours = Player.Colours});
			Course.Now.Own.push_back(Player.Who.Own);
			Course.Controls.push_back(Player.Controls);
		}
		return Course;
	}

	FGameCourse FGameCourse::Of(FSavedLevel Game)
	{
		FGameCourse Course;
		Course.Now = std::move(Game);
		Course.bGoesOn = true;
		return Course;
	}

	FGameCourse FGameCourse::Of(const FRecording& Recording)
	{
		FGameCourse Course = CourseOf(Recording.Level, Recording.Difficulty, Recording.Mode);
		for (const int32 Character : Recording.Characters)
		{
			Course.Now.Players.push_back({.Character = Character});
		}
		return Course;
	}

	FGameCourse FGameCourse::Of(const FStartAt& Start)
	{
		FGameCourse Course = CourseOf(Start.Level, Start.Difficulty, EGameMode::Single);
		Course.Now.Episode = Start.Episode;
		Course.Now.Players.push_back({.Character = Start.Character});
		return Course;
	}

	TScript<bool> EnterLevel(FGameParts& Game, FGameCourse& Course)
	{
		FSavedLevel& Now = Course.Now;
		const bool bAtOnce = std::exchange(Course.bLoadsAtOnce, false);
		const std::string SongBefore = bAtOnce && Game.Level != nullptr && !Game.Level->bHasBossSong ? Game.Level->World.Level.Music : std::string();
		if (!bAtOnce)
		{
			co_await ShowLoading(Game, Now);
		}
		FPlaySetup Setup;
		Setup.Mode = Now.Mode;
		Setup.Difficulty = Now.Difficulty;
		Setup.bSideLevel = !Now.LeftLevel.empty();
		Setup.GemsToWin = Now.GemsToWin;
		Setup.PlayerCount = static_cast<int32>(Now.Players.size());
		DressEntrants(Setup, Now, Game.Own);
		Game.Level.reset();
		TResult<FPlayWorld> World = Game.Files.LoadLevel(Now.Level, std::move(Setup));
		TResult<FPlayArt> Art = ReadPlayArt(Game.Files.Data, Game.Files.Words, Game.Files.IsEnglish());
		if (!World || !Art)
		{
			co_return false;
		}
		Game.Level = std::make_unique<FLevelInPlay>(std::move(World.Value()), std::move(Art.Value()), Game.Panel.get());
		++Game.LevelsBegun;
		FLevelInPlay& Level = *Game.Level;
		if (const Guests::FFirstThings* const Lent = Level.World.Level.Lent.get(); Lent != nullptr)
		{
			Game.Sound.ChangeSamples(Lent->Set.FirstSample, Lent->Set.Samples);
		}
		Level.Episode = Now.Episode;
		Level.Name = Now.LeftLevel.empty() ? Now.Level : Now.LeftLevel;
		Game.FitLevel(true);
		BeginCourse(Level, Course);
		FindControls(Game.Host, Course);
		CheerPlayers(Level.World, Level.State, FRandomNumbers(Level.State.Random).Next() & 0xff);
		Game.FitLevel(true);
		KeepStage(Game, Now);
		Level.Picture.BeginLight(bAtOnce ? Level.LightNow() : Game.LightBefore);
		Game.LeastLight = Level.World.Level.LeastLight;
		Level.Left = Now.LeftLevel.empty() && Course.bGoesOn ? Now.Left : nullptr;
		Now.Title = Level.World.Level.Name;
		Now.Play.reset();
		Course.bGoesOn = false;
		Course.bReturns = false;
		if (bAtOnce && !SongBefore.empty() && SongBefore == Level.World.Level.Music)
		{
			Game.Sound.SilenceEffects();
			co_return true;
		}
		if (!bAtOnce && co_await TravelToLevel(Game, Now))
		{
			Level.Picture.BeginWhite();
			Game.AddSong(Level.World.Level.Music);
		}
		else
		{
			Game.BeginSound(Level.World.Level.Music);
		}
		co_return true;
	}

	TScript<EAfterLevels> RunLevels(FGameParts& Game, FGameCourse Course)
	{
		Game.LightBefore.fill(Game.LeastLight);
		while (co_await EnterLevel(Game, Course))
		{
			const ELevelLeft How = co_await PlayLevel(Game, Course);
			Game.LightBefore = Game.Level->LightNow();
			Course.bLoadsAtOnce = How == ELevelLeft::Loaded && Game.Settings().Rules.bInstantLoads && IsInWorldOfLatest(Game, Course.Now);
			if (!Course.bLoadsAtOnce)
			{
				co_await Game.EndSound();
			}
			if (Course.bOneLevel && How == ELevelLeft::GameOver)
			{
				Course.Players.clear();
				Course.bLoadsAtOnce = true;
				continue;
			}
			if (Course.bOneLevel && How == ELevelLeft::Done)
			{
				co_return EAfterLevels::MainMenu;
			}
			if (How == ELevelLeft::Done)
			{
				if (const std::optional<EAfterLevels> After = co_await GoOn(Game, Course))
				{
					co_return *After;
				}
			}
			if (How == ELevelLeft::MainMenu || How == ELevelLeft::NewGame || How == ELevelLeft::LeaveProgram)
			{
				co_return How == ELevelLeft::MainMenu ? EAfterLevels::MainMenu : How == ELevelLeft::NewGame ? EAfterLevels::NewGame : EAfterLevels::LeaveProgram;
			}
			if (How == ELevelLeft::GameOver || Course.Now.Level.empty())
			{
				if (Course.Now.Mode == EGameMode::Single && Course.Now.Cheats == 0 && !Episodes::IsOwn(Course.Now.Episode))
				{
					Game.ShowMenus();
					Game.Menus.Stage.Clear();
					co_await EnterScore(Game.Menus, Game.Level->State.Players[0].Score);
				}
				co_return EAfterLevels::MainMenu;
			}
		}
		if (Episodes::IsOwn(Course.Now.Level))
		{
			Game.ShowMenus();
			Game.Menus.Stage.Clear();
			co_await ShowNotice(Game.Menus, "#Own Episode", {NameOfLevel(Game.Files, Course.Now.Level), "This level cannot be played"});
		}
		co_return EAfterLevels::MainMenu;
	}

	TScript<> PlayRecording(FGameParts& Game, FRecording Recording)
	{
		FGameCourse Course = FGameCourse::Of(Recording);
		Game.LightBefore.fill(Game.LeastLight);
		Game.bShowsRecording = true;
		if (co_await EnterLevel(Game, Course))
		{
			co_await PlayLevel(Game, Course, &Recording);
			co_await Game.EndSound();
		}
		Game.bShowsRecording = false;
	}
}
