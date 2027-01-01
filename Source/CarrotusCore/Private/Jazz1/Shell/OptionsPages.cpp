#include "OptionsPages.h"

#include "OptionWindow.h"
#include "Shell/SettingTurns.h"
#include "Shell/UpdateCheck.h"

#include <array>

namespace Carrotus::Jazz1
{
	namespace
	{
		const FOption Back{"Back", {}, {}, {}};

		std::string OnOff(bool bOn)
		{
			return bOn ? "On" : "Off";
		}

		/** A line that changes the player's settings by Change(Settings, By). */
		template <typename TChange>
		FOption Setting(FShellParts& Shell, std::string Name, std::string Value, TChange Change)
		{
			return {std::move(Name), std::move(Value),
				[&Shell, Change](int32 By)
				{
					FPlayerSettings Settings = Shell.Host.Settings();
					Change(Settings, By);
					Shell.Sound.SetOptions(Settings.Sound);
					Shell.Host.ChangeSettings(Settings);
				},
				{}};
		}

		FOption Page(std::string Name, FShellParts& Shell, TScript<> (*Run)(FShellParts&))
		{
			return {std::move(Name), {}, {}, [&Shell, Run]() { return Run(Shell); }};
		}

		std::vector<FOption> DisplayOptions(FShellParts& Shell)
		{
			constexpr std::array<std::string_view, 3> Widths{"Window", "16:9", "4:3"};
			constexpr std::array<std::string_view, 2> Games{"Jazz 1", "Jazz 2"};
			constexpr std::array<std::string_view, 2> Pixels{"Square", "Tall"};
			constexpr std::array<std::string_view, 3> Details{"Low", "Medium", "High"};

			const FPlayerSettings& Settings = Shell.Host.Settings();
			const FDisplayOptions& Display = Settings.Display;
			const auto Named = [](std::span<const std::string_view> Names, auto Value) { return std::string(Names[static_cast<std::size_t>(Value)]); };
			std::vector<FOption> Options;
			if (Shell.Host.IsTouched())
			{
				Options.push_back(Setting(Shell, "Touch Movement", std::string(NameOfTouchWays(Settings.Touch.Ways)), [](FPlayerSettings& S, int32 By) { TakeNext(S.Touch.Ways, By, 2); }));
				Options.push_back(Setting(Shell, "Touch Controls", std::to_string(Settings.Touch.Strength) + "%", [](FPlayerSettings& S, int32 By) { TurnTouchStrength(S.Touch, By); }));
			}
			else
			{
				Options.push_back(Setting(Shell, "Full Screen", OnOff(Display.bFullScreen),
					[](FPlayerSettings& S, int32) { S.Display.bFullScreen = !S.Display.bFullScreen; }));
			}
			if (!Shell.Host.IsTouched() && !Display.bFullScreen && !Shell.Host.WindowSizes().empty())
			{
				const FDisplaySize Now = WindowSizeOf(Shell.Host);
				Options.push_back(Setting(Shell, "Window Size", std::to_string(Now.Width) + " x " + std::to_string(Now.Height),
					[&Shell](FPlayerSettings& S, int32 By) { S.Display.WindowSize = NextWindowSize(Shell.Host, By); }));
			}
			Options.push_back(Setting(Shell, "View Width", Named(Widths, Display.ViewWidth),
				[](FPlayerSettings& S, int32 By) { TakeNext(S.Display.ViewWidth, By, 3); }));
			Options.push_back(Setting(Shell, "Camera", Named(Games, Display.FirstCamera),
				[](FPlayerSettings& S, int32 By) { TakeNext(S.Display.FirstCamera, By, 2); }));
			if (Shell.SecondGame())
			{
				Options.push_back(Setting(Shell, "HUD", std::string(NameOfHud(Display.FirstHud)), [](FPlayerSettings& S, int32 By) { TurnHud(S.Display.FirstHud, By); }));
			}
			Options.push_back(Setting(Shell, "Pixels", Named(Pixels, Display.Pixels),
				[](FPlayerSettings& S, int32 By) { TakeNext(S.Display.Pixels, By, 2); }));
			Options.push_back(Setting(Shell, "Art", Display.Art == EPictureArt::Smooth ? "Smooth" : "Pixels",
				[](FPlayerSettings& S, int32 By) { TakeNext(S.Display.Art, By, 2); }));
			Options.push_back(Setting(Shell, "Glow", OnOff(Display.bGlow), [](FPlayerSettings& S, int32) { S.Display.bGlow = !S.Display.bGlow; }));
			Options.push_back(Setting(Shell, "Lights", OnOff(Display.bLights), [](FPlayerSettings& S, int32) { S.Display.bLights = !S.Display.bLights; }));
			Options.push_back(Setting(Shell, "Screen", Display.Screen == EScreenKind::Tube ? "CRT" : "Flat",
				[](FPlayerSettings& S, int32 By) { TakeNext(S.Display.Screen, By, 2); }));
			Options.push_back(Setting(Shell, "Bonus Stage Detail", Named(Details, Settings.GroundDetail),
				[](FPlayerSettings& S, int32 By) { TakeNext(S.GroundDetail, By, 3); }));
			Options.push_back(Setting(Shell, "Pause in Background", OnOff(Display.bPauseInBackground),
				[](FPlayerSettings& S, int32) { S.Display.bPauseInBackground = !S.Display.bPauseInBackground; }));
			Options.push_back(Back);
			return Options;
		}

		FOption Volume(FShellParts& Shell, std::string Name, int32 FSoundOptions::* Which, void (FShellSound::*Turn)(bool))
		{
			constexpr int32 Whole = 100;
			const int32 Value = Shell.Sound.Options().*Which * Whole / FSoundOptions::MostVolume;
			return {std::move(Name), Value > 0 ? std::to_string(Value) : "Off",
				[&Shell, Turn](int32 By)
				{
					// Twice as far as with the keys that do the same in play.
					(Shell.Sound.*Turn)(By > 0);
					(Shell.Sound.*Turn)(By > 0);
					Shell.KeepVolumes();
				},
				{}};
		}

		std::vector<FOption> SoundOptions(FShellParts& Shell)
		{
			const FPlayerSettings& Settings = Shell.Host.Settings();
			return {Volume(Shell, "Music", &FSoundOptions::MusicVolume, &FShellSound::TurnMusic),
				Volume(Shell, "Effects", &FSoundOptions::EffectVolume, &FShellSound::TurnEffects),
				Setting(Shell, "Quality", Settings.Sound.bAsOnSoundCard ? "Original" : "Clean",
					[](FPlayerSettings& S, int32) { S.Sound.bAsOnSoundCard = !S.Sound.bAsOnSoundCard; }),
				Setting(Shell, "Sound in Background", OnOff(Settings.Display.bSoundInBackground),
					[](FPlayerSettings& S, int32) { S.Display.bSoundInBackground = !S.Display.bSoundInBackground; }),
				Back};
		}

		std::vector<FOption> Enhancements(FShellParts& Shell)
		{
			const auto Rule = [&Shell](std::string Name, bool FRules::* Which)
			{
				return Setting(Shell, std::move(Name), OnOff(Shell.Rules().*Which),
					[Which](FPlayerSettings& S, int32) { S.Rules.*Which = !(S.Rules.*Which); });
			};
			std::vector<FOption> Options{Rule("All in Sight Moves", &FRules::bAllInSightAwake), Rule("Music Goes on after Pause", &FRules::bMusicGoesOn),
				Rule("Load in Last Level", &FRules::bLoadsInLastLevel), Rule("Whole Bonus Ground", &FRules::bWholeGround),
				Rule("Whole Sound Effects", &FRules::bWholeEffects), Rule("Song Keeps Its Tempo", &FRules::bSongKeepsTempo),
				Rule("Retry Bonus Stages", &FRules::bRetryBonusStages), Rule("Full Saved Games", &FRules::bWholeSaves),
				Rule("Instant Loads", &FRules::bInstantLoads), Rule("Slow Motion Stays On", &FRules::bSlowMotionStays),
				Rule("Right Planet Numbers", &FRules::bRightPlanetNumbers), Rule("See-Through Passages", &FRules::bSeeThroughPassages),
				Rule("Enemy Helper", &FRules::bShowsEnemies), Rule("Item Helper", &FRules::bShowsItems), Rule("Level Helper", &FRules::bShowsWaysOut),
				Rule("Keep Progress After Death", &FRules::bKeepsProgress),
				Rule("Drop Through Platforms", &FRules::bDropsThrough), Rule("Infinite Level Time", &FRules::bEndlessLevelTime),
				Setting(Shell, "Auto Fire", std::string(NameOfRate(Shell.Rules().AutoFire)), TurnRate)};
			if (Shell.Host.IsTouched())
			{
				const FPlayerSettings& Settings = Shell.Host.Settings();
				Options.push_back(Setting(Shell, "Touch Fire", std::string(NameOfTouchFire(Settings, Settings.Styles.ArmsInFirstGame)),
					[](FPlayerSettings& S, int32) { TurnTouchFire(S, S.Styles.ArmsInFirstGame); }));
			}
			Options.push_back(Back);
			return Options;
		}

		std::vector<FOption> WeaponOptions(FShellParts& Shell)
		{
			const FPlayStyles& Styles = Shell.Host.Settings().Styles;
			std::vector<FOption> Options{Setting(Shell, "Weapons From", std::string(NameOfStyle(Shell.Host.Settings(), &FPlayStyles::ArmsInFirstGame)),
				[](FPlayerSettings& S, int32) { TurnStyle(S, &FPlayStyles::ArmsInFirstGame); })};
			for (const FNamedArm& Each : ArmsIn(EGame::Jazz1, Styles.ArmsInFirstGame))
			{
				Options.push_back(Setting(Shell, std::string(Each.Name), std::string(NameOfSupply(Styles.EndlessInFirstGame, Each.Arm)),
					[Arm = Each.Arm](FPlayerSettings& S, int32) { S.Styles.EndlessInFirstGame.Turn(Arm); }));
			}
			Options.push_back(Back);
			return Options;
		}

		std::vector<FOption> OtherGames(FShellParts& Shell)
		{
			std::vector<FOption> Options;
			for (const EEdition Edition : Shell.Host.OtherGames())
			{
				Options.push_back({std::string(EditionOf(Edition).Title), {}, [&Shell, Edition](int32) { Shell.Host.GoTo({Edition}); }, {}});
			}
			Options.push_back(Back);
			return Options;
		}

		TScript<> RunDisplayPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "display", [&Shell]() { return DisplayOptions(Shell); });
		}

		TScript<> RunSoundPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "sound", [&Shell]() { return SoundOptions(Shell); });
		}

		TScript<> RunEnhancementsPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "port enhancements", [&Shell]() { return Enhancements(Shell); });
		}

		TScript<> RunWeaponsPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "weapons", [&Shell]() { return WeaponOptions(Shell); });
		}

		TScript<> RunUpdatesPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "updates",
				[&Shell]()
				{
					FUpdateCheck& Updates = *Shell.Host.Updates();
					FOption Newest{"Newest Version", {}, {}, {}};
					Newest.Live = [&Updates]() { return NewsOf(Updates); };
					Newest.Press = [&Updates]() { FollowNews(Updates); };
					return std::vector<FOption>{Newest, Setting(Shell, "Check at Start", OnOff(Shell.Host.Settings().bAsksForUpdates),
						[](FPlayerSettings& S, int32) { S.bAsksForUpdates = !S.bAsksForUpdates; }), Back};
				});
		}

		TScript<> RunSwitchPage(FShellParts& Shell)
		{
			return RunOptionPage(Shell, "switch game", [&Shell]() { return OtherGames(Shell); });
		}
	}

	TScript<> RunOptions(FShellParts& Shell, bool bInPlay)
	{
		return RunOptionPage(Shell, "options",
			[&Shell, bInPlay]()
			{
				std::vector<FOption> Options{Page("Display", Shell, RunDisplayPage), Page("Sound", Shell, RunSoundPage), Page("Controls", Shell, RunControlsPage)};
				if (Shell.SecondGame())
				{
					const FPlayerSettings& Settings = Shell.Host.Settings();
					const auto Style = [&](std::string Name, EPlayStyle FPlayStyles::* Which)
					{ return Setting(Shell, std::move(Name), std::string(NameOfStyle(Settings, Which)), [Which](FPlayerSettings& S, int32) { TurnStyle(S, Which); }); };
					Options.push_back(Style("Play Style", &FPlayStyles::InFirstGame));
					Options.push_back(Settings.Finished.AreAll() ? Page("Weapons", Shell, RunWeaponsPage) : Style("Weapons", &FPlayStyles::ArmsInFirstGame));
				}
				Options.push_back(Page("Port Enhancements", Shell, RunEnhancementsPage));
				// A level goes on with what it was read with.
				if (!bInPlay && !Shell.Host.PlayersFolder().empty())
				{
					Options.push_back(Page("Mods", Shell, RunModsPage));
				}
				if (!Shell.Host.OtherGames().empty())
				{
					Options.push_back(Page("Switch Game", Shell, RunSwitchPage));
				}
				if (!bInPlay && Shell.Host.CanAddGames())
				{
					FOption& Add = Options.emplace_back(FOption{"Add Games", {}, {}, {}});
					Add.Press = [&Shell]() { Shell.Host.AddGames(); };
				}
				if (const FUpdateCheck* const Updates = Shell.Host.Updates(); !bInPlay && Updates != nullptr && Updates->MayAsk())
				{
					Options.push_back(Page("Updates", Shell, RunUpdatesPage));
				}
				Options.push_back(Back);
				return Options;
			});
	}

	TScript<> RunOptionsInPlay(FShellParts& Shell)
	{
		const EPlayStyle ArmsBefore = Shell.Host.Settings().Styles.ArmsInFirstGame;
		Shell.ShowWindows();
		co_await RunOptions(Shell, true);
		co_await Shell.TakeParty(Shell.Game.Party);
		FLevelInPlay& Level = *Shell.Level;
		const bool bNewArms = Shell.Host.Settings().Styles.ArmsInFirstGame != ArmsBefore;
		bool bNewPictures = false;
		for (int32 Player = 0; Player < Level.PlayerCount; ++Player)
		{
			const auto Place = static_cast<std::size_t>(Player);
			const TResult<std::shared_ptr<IGuest>> Found = Shell.GuestIn(Level.World.Level, Player);
			if (!Found)
			{
				co_await Shell.Fail(Found.Error());
			}
			const std::shared_ptr<IGuest>& Guest = Found.Value();
			// Weapons bring pictures of their own to the level's sheet.
			if (Guest != Level.Guests[Place] || (Guest != nullptr && bNewArms))
			{
				Level.ChangeGuest(Shell.Play, Player, Guest);
				bNewPictures = true;
			}
		}
		if (bNewPictures)
		{
			Level.EnterGuests();
			Shell.Sound.SetGuests(Level.Guests, Level.Annex);
		}
		for (int32 Player = 0; Player < Level.PlayerCount; ++Player)
		{
			if (std::shared_ptr<IPlayHud> Hud = Shell.TakeHud(Player); Hud != Level.Huds[static_cast<std::size_t>(Player)])
			{
				Level.ChangeHud(Shell.Play, Player, std::move(Hud));
				bNewPictures = true;
			}
		}
		Shell.SheetsMade += bNewPictures ? 1 : 0;
		Shell.TakeSounds(Shell.Level->Sounds);
		Shell.Shown = EShown::Level;
	}
}
