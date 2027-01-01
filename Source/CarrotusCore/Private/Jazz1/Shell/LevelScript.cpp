#include "ComingLevel.h"
#include "Episodes/EpisodeWays.h"
#include "Jazz1/Menus/MessageBoxes.h"
#include "Jazz1/Menus/PauseMenu.h"
#include "Jazz1/Play/Cheats.h"
#include "OptionsPages.h"
#include "Scripts.h"
#include "Shell/PartyInput.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr FColour Black{};
		constexpr FColour White{0x3f, 0x3f, 0x3f};
		constexpr uint8 LeavesNow = 0x46;

		/** The lines of the pause menu that change something. */
		class FPauseOptions final : public IPauseOptions
		{
		public:
			explicit FPauseOptions(FShellParts& InShell) : Shell(InShell) {}

			FValues Values() const override
			{
				const FSoundOptions& Volumes = Shell.Sound.Options();
				return {Volumes.MusicVolume, Volumes.EffectVolume, Shell.bSlowMotion, Shell.Host.Settings().GroundDetail};
			}

			void Turn(EPauseLine Line, bool bUp) override
			{
				constexpr int32 DetailCount = 3;
				if (Line == EPauseLine::SlowMotion)
				{
					Shell.bSlowMotion = !Shell.bSlowMotion;
					return;
				}
				if (Line == EPauseLine::Detail)
				{
					FPlayerSettings Settings = Shell.Host.Settings();
					const int32 Next = static_cast<int32>(Settings.GroundDetail) + (bUp ? 1 : DetailCount - 1);
					Settings.GroundDetail = static_cast<EGroundDetail>(Next % DetailCount);
					Shell.Host.ChangeSettings(Settings);
					return;
				}
				for (int32 Turns = 0; Turns < 2; ++Turns)
				{
					Line == EPauseLine::Music ? Shell.Sound.TurnMusic(bUp) : Shell.Sound.TurnEffects(bUp);
				}
			}

			bool HasPortOptions() const override { return true; }

		private:
			FShellParts& Shell;
		};

		/** Where the player is on the way to a planet it goes on between two parts of the reading, and is not seen to stand still. */
		TScript<> GoOn(FStageMap* Map)
		{
			if (Map != nullptr)
			{
				co_await Map->Fly();
			}
		}

		/** Demo is the recording that plays it; empty for the player. */
		TScript<> TakeLevel(FShellParts& Shell, TResult<FPlayWorld> Loaded, std::vector<uint8> Demo, FStageMap* Map = nullptr)
		{
			if (!Loaded)
			{
				co_await Shell.Fail(Loaded.Error());
			}
			const TResult<FPlayArt> Art = LoadPlayArt(Shell.Folder, Loaded.Value());
			if (!Art)
			{
				co_await Shell.Fail(Art.Error());
			}
			co_await GoOn(Map);
			TResult<FSoundSet> Sounds = LoadSounds(Shell.Folder, Loaded.Value().Level, Shell.Game.Episode, Shell.Rules().bWholeEffects);
			// A song that several levels have goes on in the next where nothing comes between them.
			const bool bHasSong = Shell.Level != nullptr && Shell.Level->Song != nullptr && Shell.Level->World.Level.Music == Loaded.Value().Level.Music;
			std::shared_ptr<const FSong> Song = bHasSong ? Shell.Level->Song : nullptr;
			if (TResult<FSong> Read = bHasSong ? TResult<FSong>(FError{}) : LoadSong(Shell.Folder, Loaded.Value().Level.Music))
			{
				Song = std::make_shared<FSong>(std::move(Read.Value()));
			}
			co_await GoOn(Map);
			// Whoever plays, the recordings are Jazz's.
			const bool bPlayed = Demo.empty();
			Loaded.Value().Demo = std::move(Demo);
			Shell.Level = std::make_unique<FLevelInPlay>(std::move(Loaded.Value()), Art.Value(), Shell.Play.PlayerCount);
			FSoundSet Heard = Sounds ? std::move(Sounds.Value()) : FSoundSet{};
			const FLevel& Level = Shell.Level->World.Level;
			for (int32 Player = 0; bPlayed && Player < Shell.Play.PlayerCount; ++Player)
			{
				co_await GoOn(Map);
				if (const std::shared_ptr<const FHeroLook> Hero = Shell.HeroFor(Shell.Game.Party, Player))
				{
					Shell.Level->ChangeHero(Shell.Play, Player, Hero);
					Heard.OfPlayers[static_cast<std::size_t>(Player)] = SoundsOf(Shell, *Hero, Level.SoundNames, Level.SoundRates);
				}
				const TResult<std::shared_ptr<IGuest>> Guest = Shell.GuestIn(Level, Player);
				if (!Guest)
				{
					co_await Shell.Fail(Guest.Error());
				}
				Shell.Level->ChangeGuest(Shell.Play, Player, Guest.Value());
				Shell.Level->ChangeHud(Shell.Play, Player, Shell.TakeHud(Player));
			}
			if (bPlayed)
			{
				TResult<std::shared_ptr<IAnnex>> Annex = Shell.AnnexOf(Level);
				if (!Annex)
				{
					co_await Shell.Fail(Annex.Error());
				}
				Shell.Level->TakeAnnex(Shell.Play, std::move(Annex.Value()));
			}
			Shell.Level->Song = std::move(Song);
			Shell.Level->Sounds = std::make_shared<FSoundSet>(std::move(Heard));
			Shell.SceneBefore = Shell.Level->World.Level.SceneBefore;
			++Shell.SheetsMade;
		}

		/** Reads the level the game has come to. False where the player has made it, and it is none that can be played: they are told. */
		TScript<bool> ReadLevel(FShellParts& Shell, FStageMap* Map = nullptr)
		{
			TResult<FPlayWorld> Loaded = LoadComingLevel(Shell);
			if (!Loaded && Shell.Game.Own != nullptr)
			{
				Shell.ShowWindows();
				co_await ShowOverEpisodes(Shell.Menus, "not playable", {{{}, "This level cannot be read", {}}});
				co_return false;
			}
			co_await TakeLevel(Shell, std::move(Loaded), {}, Map);
			co_return true;
		}

		/** The player has made it, and gave it a name. */
		TScript<> ShowComing(FShellParts& Shell, FComingLevel::EKind Kind, const std::optional<FPlanet>& Planet)
		{
			const FGameCourse& Game = Shell.Game;
			const std::optional<Episodes::FLevelHead> Head = HeadOfComing(Game);
			if (Head && !Head->Name.empty() && Kind != FComingLevel::EKind::AfterSkipped)
			{
				return ShowLoadingOf(Shell.Menus, Head->Name);
			}
			return ShowLoading(Shell.Menus, Planet ? Planet->Name : std::string(), {Kind, Game.World, Game.Level, Game.BonusStage});
		}

		/** The stage select knows the game's own levels alone. */
		void KeepSeen(FShellParts& Shell, bool bIsSecret)
		{
			if (Shell.Game.Own == nullptr)
			{
				Shell.Files.KeepSeen({Shell.Game.Episode, Shell.Game.World, Shell.Game.Level, bIsSecret});
			}
		}

		/** The place of a planet in its episode. One off the way there has none, and keeps the number of the one before. */
		int16 PlaceOfPlanet(const FEpisode& Episode, int32 World, int16 Before)
		{
			constexpr int32 InARow = 3;
			const int32 Place = World - Episode.FirstWorld;
			return Place >= 0 && Place < InARow ? static_cast<int16>(Place + 1) : World == Episode.LastWorld ? static_cast<int16>(InARow + 1) : Before;
		}

		/** Starts the level that was read, or goes on in it where a game was saved: from this moment, if from any. */
		std::shared_ptr<const FSavedMoment> StartOrGoOn(FShellParts& Shell)
		{
			FLevelInPlay& Level = *Shell.Level;
			FPlayState& Play = Shell.Play;
			const std::shared_ptr<const FSavedMoment> Moment = std::exchange(Shell.Moment, nullptr);
			const bool bGoesOn = Moment != nullptr && Moment->Play != nullptr && Moment->Play->PlayerCount == Play.PlayerCount;
			if (Moment != nullptr && !bGoesOn)
			{
				for (int32 Player = 0; Player < std::min(Play.PlayerCount, static_cast<int32>(Moment->Belongings.size())); ++Player)
				{
					Moment->Belongings[static_cast<std::size_t>(Player)].GiveTo(Play.Of(Player).Player);
				}
			}
			StartLevel(Level.World, Play);
			if (bGoesOn)
			{
				GoOnFrom(Level.World, Play, *Moment->Play, Moment->AwakeWidth, Moment->AwakeRows);
				Shell.ForgetPlayKeys();
				for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
				{
					Level.Output.MusicPace = Play.Of(Player).Player.FastFeet != 0 ? EMusicPace::Fast : Level.Output.MusicPace;
				}
			}
			return bGoesOn ? Moment : nullptr;
		}

		/** Its picture comes out of a colour. At once it is there in full where somebody goes on in it, and the song that is heard is not begun anew. */
		void BeginLevel(FShellParts& Shell, FColour From, bool bAtOnce = false)
		{
			FLevelInPlay& Level = *Shell.Level;
			Shell.FitLevel();
			Shell.Play.LastWorld = static_cast<int16>(Shell.Game.WorldBefore);
			const int16 PlanetsBefore = Shell.Play.Worlds;
			const std::shared_ptr<const FSavedMoment> Moment = StartOrGoOn(Shell);
			const bool bIsThere = Moment != nullptr && bAtOnce;
			for (int32 Player = 0; bIsThere && Player < Shell.Play.PlayerCount; ++Player)
			{
				Shell.Play.Of(Player).Fade = {};
			}
			if (Shell.Game.Own != nullptr)
			{
				Shell.Play.Worlds = static_cast<int16>(Shell.Game.World - Episodes::FirstOwnWorld + 1);
			}
			else if (Shell.Rules().bRightPlanetNumbers && Level.World.Demo.empty())
			{
				Shell.Play.Worlds = PlaceOfPlanet(Shell.Art.Episodes[static_cast<std::size_t>(Shell.Game.Episode)], Shell.Game.World, PlanetsBefore);
			}
			Level.EnterGuests();
			Level.EnterAnnex(Shell.Play, Moment.get());
			Shell.Sound.SetGuests(Level.Guests, Level.Annex);
			Level.Picture.Begin(Shell.Play, bIsThere ? std::nullopt : std::optional(From));
			Shell.Shown = EShown::Level;
			Shell.bSlowMotion = Shell.bSlowMotion && Shell.Rules().bSlowMotionStays;
			if (!bAtOnce || !Shell.Sound.IsPlaying(Level.Song))
			{
				Shell.Sound.SetSong(Level.Song);
				Shell.Sound.StartSong();
			}
			Shell.Sound.SetPace(EMusicPace::Normal);
		}

		std::array<bool, FParty::Most> WhoDies(FPlayState& Play)
		{
			std::array<bool, FParty::Most> Dying{};
			for (int32 Player = 0; Player < Play.PlayerCount; ++Player)
			{
				Dying[static_cast<std::size_t>(Player)] = Play.Of(Player).Player.Dying != 0;
			}
			return Dying;
		}

		/** What the latest step has done to them comes to the controllers in their hands. */
		void LetFeel(FShellParts& Shell, const std::array<bool, FParty::Most>& WereDying)
		{
			const std::array<bool, FParty::Most> AreDying = WhoDies(Shell.Play);
			for (int32 Player = 0; Player < Shell.Play.PlayerCount; ++Player)
			{
				const auto Place = static_cast<std::size_t>(Player);
				const FOwnOutput& Own = Shell.Level->Output.Of(Player);
				Shell.Shakes.Feel(ControllerOf(Shell.Input, Shell.ControlsOfParty, Place), {Own.bHurt, AreDying[Place] && !WereDying[Place], Own.Blast});
			}
		}

		void StepLevel(FShellParts& Shell, const FPlayInput& Input)
		{
			FLevelInPlay& Level = *Shell.Level;
			Level.Step(Shell.Play, Input);
			StartSounds(Shell, Level.Output);
			if (Shell.Play.LeaveTime != 0)
			{
				Shell.Sound.FadeOut(FSoundBoard::LeavingFade);
			}
		}

		/** What is left of a level's colours goes, and its picture falls apart where another game was loaded. */
		TScript<> EndLevel(FShellParts& Shell, bool bFallsApart)
		{
			FLevelInPlay& Level = *Shell.Level;
			if (bFallsApart)
			{
				Level.Dissolve.emplace();
			}
			while (StepLastFade(Shell.Play))
			{
				Level.Picture.StepLastFade(Shell.Play);
				if (Level.Dissolve)
				{
					Level.Dissolve->Step();
				}
				Shell.Sound.FadeOut(FSoundBoard::PictureFade);
				co_await FNextStep{};
			}
			Shell.Sound.FadeAway(FSoundBoard::LastFade);
			Shell.Sound.SetGuests({});
		}

		/** Does what the keys ask for that are no part of play. Whether another game was loaded. */
		TScript<bool> ObeyKeys(FShellParts& Shell, FLevelKeys& Keys)
		{
			FPlayState& Play = Shell.Play;
			EPauseLine Line = EPauseLine::ContinueGame;
			if (!Play.bOddStep)
			{
				TurnVolumes(Shell, Keys);
			}
			if (Keys.Take(ELevelKey::SlowMotion))
			{
				Shell.bSlowMotion = !Shell.bSlowMotion;
			}
			else if (!Keys.IsWaiting(ELevelKey::Pause) && Keys.Take(ELevelKey::Menu) && Play.LeaveTime == 0 && !Play.Fade.bRuns)
			{
				FPauseOptions Options(Shell);
				Shell.Menus.Keys.Forget();
				Line = co_await RunPauseMenu(Shell.Menus, Shell.Level->Window, Play.Camera.X, Options);
				Shell.KeepVolumes();
				if (Line == EPauseLine::PortOptions)
				{
					co_await RunOptionsInPlay(Shell);
				}
				Shell.ForgetPlayKeys();
				Keys.Forget();
				if (Line == EPauseLine::QuitGame)
				{
					LeavePlay(Play, ELevelExit::Quit, 0x40, 0x0f);
					co_return false;
				}
			}
			if (Play.Fade.bRuns)
			{
				co_return false;
			}
			if (Line == EPauseLine::LoadGame || Keys.Take(ELevelKey::Load))
			{
				const bool bLoaded = Play.LeaveTime == 0 && co_await LoadInPlay(Shell);
				Keys.Forget();
				if (bLoaded)
				{
					LeavePlay(Play, ELevelExit::Lost, LeavesNow, 7);
				}
				co_return bLoaded;
			}
			if ((Line == EPauseLine::SaveGame || Keys.Take(ELevelKey::Save)) && Play.LeaveTime == 0)
			{
				co_await SaveInPlay(Shell);
				Keys.Forget();
			}
			co_return false;
		}

		/** Plays the level that was read until it is over. */
		TScript<> RunLevel(FShellParts& Shell, FColour From, bool bAtOnce = false)
		{
			FPlayState& Play = Shell.Play;
			BeginLevel(Shell, From, bAtOnce);
			FLevelKeys Keys;
			FPlayInput Input;
			bool bLoaded = false;
			while (true)
			{
				const std::array<bool, FParty::Most> WereDying = WhoDies(Play);
				StepLevel(Shell, Input);
				LetFeel(Shell, WereDying);
				co_await FNextStep{};
				Keys.Step(Shell.Input, HasLostControls(Shell.Input, Shell.ControlsOfParty));
				if (Input.bPauses)
				{
					co_await PauseLevel(Shell);
					Keys.Forget();
				}
				if (IsPlayOver(Play))
				{
					break;
				}
				bool bPauses = false;
				if (IsPlayerSteered(Play))
				{
					bLoaded = co_await ObeyKeys(Shell, Keys);
					if (Shell.bLoadsAtOnce)
					{
						Play.Exit = ELevelExit::Lost;
						Shell.Sound.SetGuests({});
						co_return;
					}
					bPauses = Keys.Take(ELevelKey::Pause);
				}
				Input = Shell.InputOfPlay(bPauses);
			}
			co_await EndLevel(Shell, bLoaded);
			Shell.KeepVolumes();
		}
	}

	std::shared_ptr<const FSoundSet> SoundsOf(const FShellParts& Shell, const FHeroLook& Hero, std::span<const std::string> Names, std::span<const uint16> Rates)
	{
		return Hero.Sounds.empty() ? nullptr : std::make_shared<const FSoundSet>(LoadSounds(Shell.Folder, Hero.Sounds, Names, Rates, Shell.Game.Episode));
	}

	void StartSounds(FShellParts& Shell, const FPlayOutput& Output)
	{
		for (int32 Index = 0; Index < Output.SoundCount; ++Index)
		{
			Shell.Sound.StartEffect(Output.Sounds[static_cast<std::size_t>(Index)]);
		}
		if (Output.MusicPace != Shell.Level->Pace)
		{
			Shell.Level->Pace = Output.MusicPace;
			Shell.Sound.SetPace(Output.MusicPace, Shell.Rules().bSongKeepsTempo);
		}
	}

	TScript<> PlayLevel(FShellParts& Shell, FComingLevel::EKind Kind)
	{
		const FGameCourse& Game = Shell.Game;
		// Another game may have been loaded, which others play.
		Shell.Play.PlayerCount = Game.Party.Count;
		if (std::exchange(Shell.bLoadsAtOnce, false))
		{
			if (!co_await ReadLevel(Shell))
			{
				Shell.Play.Exit = ELevelExit::Quit;
				co_return;
			}
			KeepSeen(Shell, false);
			Shell.TakeSounds(Shell.Level->Sounds);
			co_await RunLevel(Shell, Black, true);
			co_return;
		}
		const std::optional<FPlanet> Planet = PlanetOfGame(Shell);
		Shell.ShowMenus();
		const std::unique_ptr<FStageMap> Map = std::move(Shell.Map);
		if (Map == nullptr)
		{
			co_await ShowComing(Shell, Kind, Planet);
		}
		co_await FNextStep{};
		if (!co_await ReadLevel(Shell, Map.get()))
		{
			Shell.Play.Exit = ELevelExit::Quit;
			co_return;
		}
		KeepSeen(Shell, Kind == FComingLevel::EKind::Secret);
		// What is loading can be read as long as the music before takes to go.
		while (Shell.Sound.IsFadingAway())
		{
			if (Map != nullptr)
			{
				co_await Map->Fly();
				continue;
			}
			co_await FNextStep{};
		}
		Shell.TakeSounds(Shell.Level->Sounds);
		const bool bComesFromFar = Map != nullptr || (Planet && Game.World != Game.WorldBefore);
		if (Map != nullptr)
		{
			co_await Map->Land();
		}
		else if (bComesFromFar)
		{
			co_await ApproachPlanet(Shell.Menus, *Planet);
		}
		co_await RunLevel(Shell, bComesFromFar ? White : Black);
	}

	TScript<> PlayRecording(FShellParts& Shell, FRecording Recording)
	{
		StartGame(Shell.Play, EDifficulty::Medium, Shell.Tables.BlastAnimation);
		if (Recording.IsBonusStage())
		{
			co_await PlayRecordedStage(Shell, std::move(Recording));
			co_return;
		}
		co_await TakeLevel(Shell, LoadPlayWorld(Shell.Folder, Shell.Tables, Recording.World, Recording.Level), std::move(Recording.Keys));
		Shell.TakeSounds(Shell.Level->Sounds);
		BeginLevel(Shell, Black);
		do
		{
			StepLevel(Shell, {});
			co_await FNextStep{};
			if (!Shell.Input.KeysPressed().empty())
			{
				Shell.Play.LeaveTime = LeavesNow;
			}
		} while (!IsPlayOver(Shell.Play));
		co_await EndLevel(Shell, false);
	}
}
