#include "Episodes/EpisodeWays.h"
#include "GameScripts.h"
#include "Guests/OtherSaves.h"
#include "Shell/PartyControls.h"
#include "Shell/WayBack.h"

#include <algorithm>
#include <array>

namespace Carrotus::Jazz2
{
	namespace
	{
		constexpr std::string_view Introduction = "INTRO";
		constexpr std::string_view Logo = "LOGO";

		/** Whoever escapes from a film and does so again at once wants to see none of the others. */
		TScript<bool> IsEscapedAgain(FGameParts& Game)
		{
			constexpr int32 WaitsFor = 250;
			FMenuStage& Stage = Game.Menus.Stage;
			for (const int32 Since = Stage.Clock.Milliseconds(); Stage.Clock.Milliseconds() < Since + WaitsFor;)
			{
				Stage.ShowNothing();
				co_await FNextStep{};
				if (Game.Menus.Keys.Take() == EMenuKey::Escape)
				{
					co_return true;
				}
			}
			co_return false;
		}

		/** Whether the last of them was seen through: it ends in white. */
		TScript<bool> ShowFirstFilms(FGameParts& Game)
		{
			constexpr std::array<std::string_view, 6> Films{Logo, "", "GOD", "P2", "AVALON", Introduction};
			bool bSeen = false;
			for (const std::string_view Film : Films)
			{
				bSeen = Film.empty() ? co_await ShowMakersLogo(Game) : co_await PlayFilm(Game, std::string(Film));
				if (!bSeen && co_await IsEscapedAgain(Game))
				{
					co_return false;
				}
			}
			co_return bSeen;
		}

		/** What is shown while nobody touches the menus. The title comes again after each. */
		class FIdleShows
		{
		public:
			explicit FIdleShows(const FGameFolder& Folder) : Recordings(Folder.Names(".j2m")) {}

			bool AreThere() const { return !Recordings.empty(); }

			/** Whether the title comes out of the white a film has ended with. */
			TScript<bool> ShowNext(FGameParts& Game)
			{
				constexpr int32 ShowsAround = 3;
				if (Next == EShow::Recording && ++Shows == ShowsAround)
				{
					Shows = 0;
					Next = EShow::Introduction;
					co_await ShowMakersLogo(Game);
					co_return false;
				}
				switch (Next)
				{
				case EShow::Introduction:
					Next = EShow::Scores;
					co_return co_await PlayFilm(Game, std::string(Introduction));
				case EShow::Scores:
					Next = EShow::Logo;
					co_await ShowScoresShortly(Game.Menus);
					break;
				case EShow::Logo:
					Next = EShow::Recording;
					co_await PlayFilm(Game, std::string(Logo));
					break;
				default:
					co_await ShowRecording(Game);
					break;
				}
				co_return false;
			}

		private:
			enum class EShow : uint8
			{
				Recording,
				Introduction,
				Scores,
				Logo,
			};

			TScript<> ShowRecording(FGameParts& Game)
			{
				const TResult<std::vector<uint8>> Bytes = Game.Files.Folder.Read(Recordings[Recording]);
				Recording = (Recording + 1) % Recordings.size();
				TResult<FRecording> Read = Bytes ? ReadRecording(Bytes.Value()) : TResult<FRecording>(Bytes.Error());
				if (Read)
				{
					co_await PlayRecording(Game, std::move(Read.Value()));
				}
			}

			std::vector<std::string> Recordings;
			std::size_t Recording = 0;
			EShow Next = EShow::Recording;
			int32 Shows = 0;
		};

		EVisitor VisitorOf(int32 Character)
		{
			return Character == Character::FirstJazz ? EVisitor::FirstJazz : Character == Character::Spaz ? EVisitor::Spaz : Character == Character::Lori ? EVisitor::Lori : EVisitor::SecondJazz;
		}

		int32 CharacterOf(EVisitor Who)
		{
			return Who == EVisitor::FirstJazz ? Character::FirstJazz : Who == EVisitor::Spaz ? Character::Spaz : Who == EVisitor::Lori ? Character::Lori : Character::Jazz;
		}

		std::vector<FVisitor> VisitorsOf(const std::vector<FNewGame::FEntrant>& Players)
		{
			std::vector<FVisitor> Visitors;
			std::ranges::transform(Players, std::back_inserter(Visitors), [](const FNewGame::FEntrant& Player) { return FVisitor(VisitorOf(Player.Who.Character), Player.Who.Own); });
			return Visitors;
		}

		/** Players from another game's menus, who wear what is usual in their places. */
		std::vector<FNewGame::FEntrant> EntrantsOf(const std::vector<FVisitor>& Visitors, const FGameParts& Game)
		{
			const IShellHost& Host = Game.Host;
			const auto Playing = std::span(Visitors).first(std::min<std::size_t>(Visitors.size(), FSecondGameOptions::MostPlayers));
			const std::vector<EControlSet> Controls = ControlsOf(Host.Settings().SecondGame, Host, static_cast<int32>(Playing.size()));
			std::vector<FNewGame::FEntrant> Entrants;
			for (const FVisitor& Visitor : Playing)
			{
				const int32 Own = Game.Own.NumberOf(Visitor.Own);
				Entrants.push_back({.Who = Own != 0 ? Game.Menus.WhoIs(Own) : FWho{CharacterOf(Visitor.Rabbit), {}}, .Controls = Controls[Entrants.size()]});
			}
			return Entrants;
		}

		/** The level that a visit begins with; empty where there is no such episode. */
		std::string FirstLevelOf(const std::string& Episode, const FGameParts& Game, int32 Difficulty)
		{
			if (const std::optional<Episodes::FOwnEpisode> Own = Game.Files.OwnEpisode(Episode))
			{
				return Episodes::LevelIn(Episode).empty() ? Episodes::NameOf(*Own, Own->FirstLevel()) : Episode;
			}
			const std::vector<FEpisode> All = ReadEpisodes(Game.Files, Game.Kept);
			const auto Found = std::ranges::find(All, Episode, &FEpisode::File);
			return Found != All.end() ? BeginningOf(Found->Content.FirstLevel, Difficulty) : std::string();
		}

		std::optional<FGameCourse> CourseOf(const FVisit& Visit, const FGameParts& Game)
		{
			FNewGame New;
			New.Level = FirstLevelOf(Visit.Episode, Game, Visit.Difficulty);
			// A name of an own episode's can be that of one of its levels.
			New.Episode = Visit.Episode.substr(0, Visit.Episode.find('/'));
			if (New.Level.empty())
			{
				return std::nullopt;
			}
			New.Difficulty = Visit.Difficulty;
			New.Players = EntrantsOf(Visit.Who, Game);
			New.Mode = New.Players.size() > 1 ? EGameMode::Cooperative : EGameMode::Single;
			FGameCourse Course = FGameCourse::Of(New);
			Course.bOneLevel = IsOneLevel(Visit);
			Course.bLoadsAtOnce = Course.bOneLevel;
			return Course;
		}

		/** A game that was saved here, for somebody from another game's menus. */
		TScript<std::optional<FGameCourse>> ChooseSavedCourse(FGameParts& Game)
		{
			Game.ShowMenus();
			Game.Menus.Stage.Clear();
			Game.BeginSound("Menu");
			FLoadChoice Load = co_await RunLoadPage(Game.Menus);
			co_await Game.EndSound();
			co_return Load.Game ? std::optional(FGameCourse::Of(std::move(*Load.Game))) : std::nullopt;
		}

		TScript<> LeaveProgram(FGameParts& Game)
		{
			Game.BeginSound("Order");
			co_await RunLeavingPage(Game.Menus);
			Game.Silence();
			Game.bIsOver = true;
			co_await FNextStep{};
		}

		/** The main page and all behind it; nothing where the player is about to leave the program. */
		TScript<std::optional<FGameCourse>> ChooseGame(FGameParts& Game, FIdleShows& Idle, bool bBeginsAnew, bool bOutOfWhite)
		{
			FMenus& Menus = Game.Menus;
			while (true)
			{
				int32 Line = 0;
				EMainChoice Choice = EMainChoice::NewGame;
				Game.ShowMenus();
				Menus.Stage.Clear();
				Game.BeginSound("Menu");
				if (!bBeginsAnew)
				{
					co_await ShowTitle(Menus, bOutOfWhite);
				}
				while (Choice != EMainChoice::LeftAlone)
				{
					Choice = std::exchange(bBeginsAnew, false) ? EMainChoice::NewGame : co_await RunMainPage(Menus, Line, Idle.AreThere());
					if (Choice == EMainChoice::NewGame)
					{
						const std::optional<FNewGame> New = co_await RunNewGame(Menus);
						if (New && New->OtherGame)
						{
							co_await Game.EndSound();
							Game.Host.GoTo({*New->OtherGame, false, FVisit{Game.Files.Edition, New->Episode, New->Difficulty, VisitorsOf(New->Players)}});
							co_await FNextStep{};
						}
						else if (New)
						{
							co_return FGameCourse::Of(*New);
						}
					}
					else if (Choice == EMainChoice::LoadGame)
					{
						FLoadChoice Load = co_await RunLoadPage(Menus, GamesWithSaves(Game.Host));
						if (Load.Game)
						{
							co_return FGameCourse::Of(std::move(*Load.Game));
						}
						if (Load.Elsewhere)
						{
							co_await Game.EndSound();
							Game.Host.GoTo({*Load.Elsewhere, false, FVisit{.Home = Game.Files.Edition, .bGoesOn = true}});
							co_await FNextStep{};
						}
						continue;
					}
					else if (Choice == EMainChoice::HighScores)
					{
						co_await RunScoresPage(Menus);
					}
					else if (Choice == EMainChoice::Options)
					{
						co_await RunOptions(Menus);
					}
					else if (Choice == EMainChoice::Quit)
					{
						co_return std::nullopt;
					}
					Line = 0;
				}
				Game.Sound.PauseSong();
				bOutOfWhite = co_await Idle.ShowNext(Game);
			}
		}
	}

	TScript<> RunProgram(FGameParts& Game, std::optional<FStartAt> StartAt)
	{
		FIdleShows Idle(Game.Files.Folder);
		EAfterLevels After = EAfterLevels::MainMenu;
		bool bOutOfWhite = false;
		if (!StartAt)
		{
			bOutOfWhite = co_await ShowFirstFilms(Game);
		}
		else if (!StartAt->Level.empty())
		{
			After = co_await RunLevels(Game, FGameCourse::Of(*StartAt));
		}
		while (After != EAfterLevels::LeaveProgram)
		{
			std::optional<FGameCourse> Course = co_await ChooseGame(Game, Idle, After == EAfterLevels::NewGame, std::exchange(bOutOfWhite, false));
			co_await Game.EndSound();
			After = Course ? co_await RunLevels(Game, std::move(*Course)) : EAfterLevels::LeaveProgram;
		}
		co_await LeaveProgram(Game);
	}

	TScript<> RunVisit(FGameParts& Game, FVisit Visit)
	{
		const std::optional<FGameCourse> Course = Visit.bGoesOn ? co_await ChooseSavedCourse(Game) : CourseOf(Visit, Game);
		const EAfterLevels After = Course ? co_await RunLevels(Game, *Course) : EAfterLevels::MainMenu;
		if (After == EAfterLevels::LeaveProgram && Visit.Desk == nullptr)
		{
			co_await LeaveProgram(Game);
			co_return;
		}
		Game.ShowMenus();
		Game.Menus.Stage.ShowNothing();
		Game.Host.GoTo(AfterVisit(Visit));
		co_await FNextStep{};
	}
}
