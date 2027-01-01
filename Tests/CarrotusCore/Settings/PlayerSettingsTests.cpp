#include "Settings/PlayerSettings.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

TEST_CASE("The settings written are the settings read", "[Settings]")
{
	CHECK(ReadPlayerSettings(WritePlayerSettings({})) == FPlayerSettings{});

	FPlayerSettings Settings;
	Settings.Display.bFullScreen = true;
	Settings.Display.WindowSize = {2480, 1395};
	Settings.Display.bPauseInBackground = false;
	Settings.Display.bSoundInBackground = true;
	Settings.Display.ViewWidth = EViewWidth::Original;
	Settings.Rules = {.bAllInSightAwake = false, .bMusicGoesOn = false, .bLoadsInLastLevel = true, .bWholeGround = false, .bWholeEffects = false,
		.bSongKeepsTempo = false, .bRetryBonusStages = false, .bWholeSaves = false, .bInstantLoads = false, .bSlowMotionStays = true, .bRightPlanetNumbers = true, .bSeeThroughPassages = true, .bShowsEnemies = true, .bShowsItems = true, .bShowsWaysOut = true, .bEndlessLevelTime = true,
		.bDropsThrough = true, .bKeepsProgress = true,
		.AutoFire = EAutoFire::Rapid, .bLifeForGems = true,
		.bPepperAlone = true, .bSnowGoesOn = true, .bFlagDrops = true, .bAllParties = true};
	Settings.Styles = {EPlayStyle::SecondGame, EPlayStyle::FirstGame, EPlayStyle::SecondGame, EPlayStyle::FirstGame};
	Settings.Styles.EndlessInFirstGame.Turn(EArm::Tnt);
	Settings.Styles.EndlessInSecondGame.Turn(EArm::Ice);
	Settings.Styles.EndlessInSecondGame.Turn(EArm::Electro);
	Settings.Finished = {true, true};
	Settings.Display.Pixels = EPixelShape::Square;
	Settings.Display.Art = EPictureArt::Smooth;
	Settings.Display.bGlow = true;
	Settings.Touch = {ETouchWays::Stick, true, 80};
	Settings.bAsksForUpdates = false;
	Settings.Display.bLights = true;
	Settings.Display.FirstCamera = ELike::SecondGame;
	Settings.Display.SecondCamera = ELike::FirstGame;
	Settings.Display.FirstHud = EHud::SecondGame;
	Settings.Display.SecondHud = EHud::FirstGame;
	Settings.Display.Screen = EScreenKind::Tube;
	Settings.Controls.Rebind(EAction::Jump, 0, "SpaceBar");
	Settings.Controls.SetKeys(EAction::Weapon2, {});
	Settings.GroundDetail = EGroundDetail::Low;
	FSecondGameOptions& Second = Settings.SecondGame;
	Second.MusicVolume = 0;
	Second.EffectVolume = 100;
	Second.bOriginalSound = true;
	Second.bAmbientLight = false;
	Second.Language = "Dutch";
	Second.SecondKeyboard.Rebind(EAction::Fire, 0, "U");
	Second.PlayerCount = 4;
	Second.Players[2] = {.Name = "Three = \"3\"", .Rabbit = FLocalPlayer::FirstJazz, .Colours = 0xfe5a2c10, .Controls = ControllerSet(3), .Own = "my rabbit"};
	Settings.LastEdition = "jazz2";
	Settings.ModOptions = {false, {"Winter", "Red = blue"}};
	Settings.GameFolders = {R"(D:\Games\Jazz 2)", "/home/player/jazz = one"};
	CHECK(ReadPlayerSettings(WritePlayerSettings(Settings)) == Settings);
}

TEST_CASE("A setting that is missing or cannot be read takes its default", "[Settings]")
{
	const FPlayerSettings Settings = ReadPlayerSettings("display.window_size = 1280by720\ndisplay.full_screen = maybe\nno setting\nother = 1\n"
														"shell.game_folder.10 = b\nshell.game_folder.2 = a\nshell.game_folder.x = c\nshell.game_folder.3 =\n");
	CHECK(Settings.Display == FDisplayOptions{});
	CHECK(Settings.Display.FirstHud == EHud::Automatic);
	CHECK(Settings.LastEdition.empty());
	CHECK(Settings.GameFolders == std::vector<std::string>{"a", "b"});
}

TEST_CASE("A number that no setting has takes the nearest or the default", "[Settings]")
{
	const FSecondGameOptions Read = ReadPlayerSettings("second_game.players = 9\nsecond_game.music_volume = -5\nsecond_game.player_1.rabbit = 77\n"
														"second_game.player_2.controls = controller_9\nsecond_game.player_5.rabbit = 1\n").SecondGame;
	CHECK(Read.PlayerCount >= 1);
	CHECK(Read.PlayerCount <= FSecondGameOptions::MostPlayers);
	CHECK(Read.MusicVolume >= 0);
	CHECK(Read.Players[0].Rabbit >= 0);
	CHECK(Read.Players[0].Rabbit < FLocalPlayer::RabbitCount);
	CHECK(Read.Players[1].Controls == FSecondGameOptions{}.Players[1].Controls);
}

TEST_CASE("Weapons without end are read by their names, and what is none is passed over", "[Settings][Arms]")
{
	const FPlayStyles Styles = ReadPlayerSettings("play_style.first_game_infinite = tnt carrot toaster\nplay_style.second_game_infinite =\n").Styles;
	FArmSet Named;
	Named.Turn(EArm::Toaster);
	Named.Turn(EArm::Tnt);
	CHECK(Styles.EndlessInFirstGame == Named);
	CHECK(Styles.EndlessInSecondGame == FArmSet{});
}

TEST_CASE("The keys a text names replace an action's own, and a key named twice goes to the last", "[Settings]")
{
	const FPlayerSettings Settings = ReadPlayerSettings("controls.jump = Z X\ncontrols.fire = X\ncontrols.weapon_1 =\n");
	CHECK(Settings.Controls.Keys(EAction::Jump) == std::vector<std::string>{"Z"});
	CHECK(Settings.Controls.Keys(EAction::Fire) == std::vector<std::string>{"X"});
	CHECK(Settings.Controls.Keys(EAction::Weapon1).empty());
	CHECK(Settings.Controls.Keys(EAction::Left) == FControlBindings::Defaults().Keys(EAction::Left));
}
