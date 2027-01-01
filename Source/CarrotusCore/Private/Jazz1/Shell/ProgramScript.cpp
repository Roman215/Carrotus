#include "ComingLevel.h"
#include "Episodes/EpisodeWays.h"
#include "Guests/OtherEpisodes.h"
#include "Guests/OtherSaves.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/HighScoreMenu.h"
#include "Jazz1/Menus/LoadMenu.h"
#include "Jazz1/Menus/MessageBoxes.h"
#include "OptionsPages.h"
#include "Scripts.h"
#include "Shell/WayBack.h"

#include <algorithm>
#include <charconv>
#include <utility>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr int32 PointsPerCount = 10;

		void ComeBackToMenus(FShellParts& Shell)
		{
			Shell.ShowMenus();
			Shell.TakeMenuSounds();
			Shell.StartMenuMusic();
		}

		TScript<> ShowMenuScene(FShellParts& Shell, std::string Name)
		{
			co_await ShowScene(Shell, std::move(Name));
			ComeBackToMenus(Shell);
		}

		uint32 BestScore(const FPlayState& Play)
		{
			uint32 Best = 0;
			for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
			{
				Best = std::max(Best, Play.Of(Player).Player.Score);
			}
			return Best;
		}

		/** An episode that a player has made begins, with its first level or the one that Name is of; false where it is not there any more. */
		bool BeginOwn(const FShellParts& Shell, std::string_view Name, FGameCourse& Game)
		{
			const std::vector<Episodes::FOwnEpisode> All = Shell.EpisodesOfPlayer();
			const Episodes::FOwnEpisode* const Own = Episodes::FindIn(All, Name);
			const std::string_view Level = Episodes::LevelIn(Name);
			const std::optional<Episodes::FOwnEpisode::FPlace> First = Own != nullptr ? Own->PlaceOf(Level.empty() ? Own->FirstLevel() : Level) : std::nullopt;
			if (First)
			{
				Game.Own = std::make_shared<const Episodes::FOwnEpisode>(*Own);
				Game.World = Episodes::FirstOwnWorld + First->World;
				Game.Level = First->Level;
			}
			return First.has_value();
		}

		/** An episode from its first level to its high score, which those that players have made do not have. True where the menus have not come back yet. */
		TScript<bool> PlayEpisode(FShellParts& Shell, FGameChoice Choice, FParty Party)
		{
			StartGame(Shell.Play, Choice.Difficulty, Shell.Tables.BlastAnimation, Party.Count);
			FGameCourse& Game = Shell.Game;
			Game = {Choice.Episode, Choice.World, Choice.Level, Choice.BonusStage, false, Game.WorldBefore, Party, nullptr, Choice.bOneLevel};
			if (!Choice.Own.empty() && !BeginOwn(Shell, Choice.Own, Game))
			{
				co_return true;
			}
			if (Shell.Map != nullptr || Game.Own != nullptr)
			{
				Shell.SceneBefore.clear();
			}
			Shell.EndMusic();
			co_await Shell.TakeParty(Party);
			Shell.TakeControls();
			if (Choice.IsBonusOnly())
			{
				Game.Episode = 0;
				co_await RunBonusEpisode(Shell);
				co_return true;
			}
			if (co_await RunLevels(Shell) || Game.Own != nullptr)
			{
				co_return true;
			}
			ComeBackToMenus(Shell);
			co_await ShowMainMenu(Shell.Menus);
			co_await ShowHighScores(Shell.Menus, Game.Episode, BestScore(Shell.Play) * PointsPerCount);
			co_return false;
		}

		EVisitor VisitorOf(EHero Hero)
		{
			return Hero == EHero::Jazz ? EVisitor::FirstJazz : Hero == EHero::Spaz ? EVisitor::Spaz : Hero == EHero::Lori ? EVisitor::Lori : EVisitor::SecondJazz;
		}

		EHero HeroOf(EVisitor Who)
		{
			return Who == EVisitor::FirstJazz ? EHero::Jazz : Who == EVisitor::Spaz ? EHero::Spaz : Who == EVisitor::Lori ? EHero::Lori : EHero::SecondJazz;
		}

		std::vector<FVisitor> VisitorsOf(const FParty& Party)
		{
			std::vector<FVisitor> Visitors;
			for (int32 Player = 0; Player < Party.Count; ++Player)
			{
				Visitors.emplace_back(VisitorOf(Party.Of(Player)), Party.Own[static_cast<std::size_t>(Player)]);
			}
			return Visitors;
		}

		FParty PartyOf(std::span<const FVisitor> Visitors, const Mods::FCast& Cast)
		{
			FParty Party;
			Party.Count = std::clamp(static_cast<int32>(Visitors.size()), 1, FParty::Most);
			for (std::size_t Player = 0; Player < std::min(Visitors.size(), Party.Own.size()); ++Player)
			{
				// Whom they play like is what their folder says today.
				const Mods::FCharacter* const Own = Cast.Get(Cast.NumberOf(Visitors[Player].Own));
				Party.Heroes[Player] = Own != nullptr ? Guests::HeroOf(*Own) : HeroOf(Visitors[Player].Rabbit);
				Party.Own[Player] = Visitors[Player].Own;
			}
			return Party;
		}

		/** Over to another game, where one of its episodes is played. */
		TScript<> GoToEpisode(FShellParts& Shell, const FOtherEpisode& Episode, EDifficulty Difficulty, const FParty& Party)
		{
			Shell.EndMusic();
			Shell.Host.GoTo({Episode.Game, false, FVisit{Shell.Edition, Episode.Key, static_cast<int32>(Difficulty), VisitorsOf(Party)}});
			co_await FNextStep{};
		}

		/** How hard, and which episode; nothing where the player goes back, or to one of another game. */
		TScript<std::optional<FGameChoice>> ChooseWhere(FShellParts& Shell, FParty Party)
		{
			const std::optional<FDifficultyPictures> OfGuest = Shell.DifficultiesOf(Party);
			const std::optional<EDifficulty> Difficulty = co_await ChooseDifficulty(Shell.Menus, OfGuest ? *OfGuest : Shell.Art.Pictures.Difficulties);
			while (Difficulty)
			{
				const std::vector<FOtherEpisode>& Others = Shell.OtherEpisodes();
				const std::vector<FOtherEpisode> More = ReadMoreEpisodes(Shell.Host, EGame::Jazz1);
				const std::optional<FColouredPicture> Stages = PictureOfStages(Shell);
				const FWaysBeyond Beyond{Stages ? &*Stages : nullptr, Others.empty() ? nullptr : &Others.front().Picture, More.empty() ? nullptr : &More.front().Picture};
				const std::optional<FGameChoice> Choice = co_await ChooseEpisode(Shell.Menus, *Difficulty, Beyond);
				if (Choice && Choice->IsAmongStages())
				{
					if (const std::optional<FGameChoice> Stage = co_await ChooseStage(Shell, *Difficulty))
					{
						co_return Stage;
					}
					continue;
				}
				const bool bIsMore = Choice && Choice->IsAmongMore();
				if (!Choice || (!bIsMore && !Choice->IsElsewhere()))
				{
					co_return Choice;
				}
				const std::vector<FOtherEpisode>& Offered = bIsMore ? More : Others;
				if (const std::optional<std::size_t> Place = co_await ChooseOtherEpisode(Shell.Menus, Offered, bIsMore ? "more episodes" : "other games"))
				{
					const FOtherEpisode& Chosen = Offered[*Place];
					if (Chosen.Game == Shell.Edition)
					{
						co_return FGameChoice{.Difficulty = *Difficulty, .Own = Chosen.Key};
					}
					co_await GoToEpisode(Shell, Chosen, *Difficulty, Party);
					co_return std::nullopt;
				}
			}
			co_return std::nullopt;
		}

		TScript<> PlayNewGame(FShellParts& Shell)
		{
			const std::optional<FParty> Party = co_await ChooseParty(Shell);
			if (Party)
			{
				Shell.ExpectParty(*Party);
			}
			const std::optional<FGameChoice> Choice = Party ? co_await ChooseWhere(Shell, *Party) : std::nullopt;
			if (Choice && Choice->bShowsEnding)
			{
				Shell.EndMusic();
				co_await ShowMenuScene(Shell, EndingOf(Choice->Episode));
			}
			else if (Choice && co_await PlayEpisode(Shell, *Choice, *Party))
			{
				ComeBackToMenus(Shell);
			}
		}

		/** Others are the editions whose saved games are offered as well. True where the menus have not come back yet. */
		TScript<bool> GoOnWithSavedGame(FShellParts& Shell, std::vector<EEdition> Others)
		{
			const std::optional<FSavedChoice> Choice = co_await ChooseSavedGame(Shell.Menus, std::move(Others));
			if (Choice && Choice->Elsewhere)
			{
				Shell.EndMusic();
				Shell.Host.GoTo({*Choice->Elsewhere, false, FVisit{.Home = Shell.Edition, .bGoesOn = true}});
				co_await FNextStep{};
				co_return false;
			}
			const std::optional<FSavedGame> Saved = Choice ? Shell.Files.Load(Choice->Slot) : std::nullopt;
			if (!Saved)
			{
				co_return false;
			}
			FGameCourse Coming = Shell.Game;
			if (!FindPlace(Shell, *Saved, Coming))
			{
				co_await ShowOverEpisodes(Shell.Menus, "not there", {{{}, "This episode is missing", {}}});
				co_return false;
			}
			Shell.Files.Slots.Remember(Choice->Slot);
			StartGame(Shell.Play, Saved->Difficulty, Shell.Tables.BlastAnimation, Saved->Party.Count);
			co_await TakeSavedGame(Shell, *Saved, std::move(Coming));
			Shell.EndMusic();
			co_await RunLevels(Shell);
			co_return true;
		}

		TScript<> ShowRecording(FShellParts& Shell, int32 Number)
		{
			constexpr int32 FadeSteps = 15;

			const TResult<std::vector<uint8>> File = Shell.Folder.Read(RecordingFile(Number));
			TResult<FRecording> Recording = File ? ReadRecording(File.Value()) : TResult<FRecording>(File.Error());
			if (!Recording)
			{
				co_return;
			}
			co_await Shell.Menus.Screen.FadeOut(FadeSteps);
			Shell.EndMusic();
			const bool bSlowMotion = std::exchange(Shell.bSlowMotion, false);
			co_await PlayRecording(Shell, std::move(Recording.Value()));
			Shell.bSlowMotion = bSlowMotion;
			ComeBackToMenus(Shell);
		}

		/** What the menu shows when nobody touches it, one thing each time: the recordings, some after the high scores, and the start again. */
		TScript<> ShowSomething(FShellParts& Shell, int32& Turn)
		{
			constexpr int32 RecordingCount = 4;
			constexpr int32 FadeSteps = 15;

			if (Turn > RecordingCount)
			{
				Turn = 1;
				co_await Shell.Menus.Screen.FadeOut(FadeSteps);
				co_await ShowMenuScene(Shell, "STARTUP");
				co_return;
			}
			if (Turn % 2 == 0)
			{
				co_await ShowHighScores(Shell.Menus, 0, 0);
			}
			co_await ShowRecording(Shell, Turn++);
		}
	}

	TScript<> RunVisit(FShellParts& Shell, FVisit Visit)
	{
		constexpr int32 LastFadeSteps = 31;

		if (Visit.bGoesOn)
		{
			Shell.StartMenuMusic();
			co_await ShowMainMenu(Shell.Menus);
			co_await GoOnWithSavedGame(Shell, {});
		}
		else if (Episodes::IsOwn(Visit.Episode))
		{
			co_await PlayEpisode(Shell, {.Difficulty = static_cast<EDifficulty>(Visit.Difficulty), .Own = Visit.Episode, .bOneLevel = IsOneLevel(Visit)}, PartyOf(Visit.Who, Shell.Cast));
		}
		else
		{
			int32 Episode = 0;
			std::from_chars(Visit.Episode.data(), Visit.Episode.data() + Visit.Episode.size(), Episode);
			const FEpisode& Begins = Shell.Art.Episodes[std::min(static_cast<std::size_t>(Episode), FMenuArt::BonusEpisode)];
			co_await PlayEpisode(Shell, {static_cast<EDifficulty>(Visit.Difficulty), Episode, Begins.FirstWorld, Begins.FirstBonusStage}, PartyOf(Visit.Who, Shell.Cast));
		}
		if (Shell.Shown == EShown::Menus)
		{
			Shell.EndMusic();
			co_await Shell.Menus.Screen.FadeOut(LastFadeSteps);
		}
		Shell.ShowMenus();
		Shell.Host.GoTo(AfterVisit(Visit));
		co_await FNextStep{};
	}

	TScript<> RunProgram(FShellParts& Shell, bool bShowsStart)
	{
		constexpr int32 LastFadeSteps = 31;

		FMenus& Menus = Shell.Menus;
		Shell.StartMenuMusic();
		if (bShowsStart)
		{
			co_await ShowMenuScene(Shell, "STARTUP");
		}
		co_await ShowMainMenu(Menus);
		int32 Turn = 1;
		while (true)
		{
			const EMenuAnswer Answer = co_await RunMainMenu(Menus);
			const auto Item = static_cast<EMainMenuItem>(Menus.Item);
			if (Answer == EMenuAnswer::Cancelled || (Answer == EMenuAnswer::Chosen && Item == EMainMenuItem::Exit))
			{
				break;
			}
			if (Answer == EMenuAnswer::LeftAlone)
			{
				co_await ShowSomething(Shell, Turn);
			}
			else if (Answer == EMenuAnswer::Chosen)
			{
				switch (Item)
				{
				case EMainMenuItem::NewGame:
					co_await PlayNewGame(Shell);
					break;
				case EMainMenuItem::LoadGame:
					if (co_await GoOnWithSavedGame(Shell, GamesWithSaves(Shell.Host)))
					{
						ComeBackToMenus(Shell);
					}
					break;
				case EMainMenuItem::Instructions:
					co_await ShowMenuScene(Shell, "INSTRUCT");
					break;
				case EMainMenuItem::Options:
					co_await RunOptions(Shell);
					Menus.Screen.SweepSnow();
					break;
				case EMainMenuItem::OrderInfo:
					co_await ShowMenuScene(Shell, "ORDER");
					break;
				case EMainMenuItem::Exit:
					break;
				}
			}
			if (!Menus.bIsMenuDrawn)
			{
				co_await ShowMainMenu(Menus);
			}
		}
		co_await Menus.Screen.FadeOut(LastFadeSteps);
		co_await ShowScene(Shell, "END");
		Shell.bIsOver = true;
	}
}
