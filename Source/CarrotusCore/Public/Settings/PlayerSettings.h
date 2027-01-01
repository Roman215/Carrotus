#pragma once

#include "Foundation/Types.h"
#include "Guests/ArmSet.h"
#include "Guests/AutoFire.h"
#include "Input/ControllerKinds.h"
#include "Guests/PlayStyle.h"
#include "Input/ControlBindings.h"
#include "Mods/PlayersMods.h"
#include "Presentation/GuideWishes.h"

#include <array>
#include <compare>
#include <string>
#include <string_view>
#include <vector>

namespace Carrotus
{
	/** A size in display pixels, ordered by width, then height. */
	struct FDisplaySize
	{
		int32 Width = 0;
		int32 Height = 0;

		bool IsSet() const { return Width > 0 && Height > 0; }
		auto operator<=>(const FDisplaySize&) const = default;
	};

	/** How much of a level the screen shows across: as much as the window's shape holds, as much as a 16:9 one, or as the game itself did. */
	enum class EViewWidth : uint8
	{
		Window,
		Wide,
		Original,
	};

	/** The shape of a game's pixels: square, or as tall as a monitor of the time drew them, 1.2 times as tall as wide. */
	enum class EPixelShape : uint8
	{
		Square,
		Tall,
	};

	enum class EPictureArt : uint8
	{
		/** Every pixel of the game a square with sharp edges. */
		Pixels,
		/** The steps between them made smooth. */
		Smooth,
	};

	enum class EScreenKind : uint8
	{
		Flat,
		/** A monitor with a picture tube: lines, stripes and all. */
		Tube,
	};

	/** What is under the left thumb on a screen that is touched. */
	enum class ETouchWays : uint8
	{
		Cross,
		/** Wherever the thumb lands, and as far as it is pushed. */
		Stick,
	};

	/** The controls drawn over the game on such a screen. */
	struct FTouchOptions
	{
		static constexpr int32 LeastStrength = 10;
		static constexpr int32 MostStrength = 100;
		static constexpr int32 StrengthStep = 10;

		ETouchWays Ways = ETouchWays::Cross;
		/** The button to fire goes on by itself until it is touched again, wherever a held one goes on firing. */
		bool bFireStays = false;
		/** How clearly they show, in hundredths. */
		int32 Strength = 50;

		bool operator==(const FTouchOptions&) const = default;
	};

	/** Whose of the two games something is like. */
	enum class ELike : uint8
	{
		FirstGame,
		SecondGame,
	};

	/** Whose way a game has to show what the player has: a panel below the level, or signs in its corners. */
	enum class EHud : uint8
	{
		/** That of the game somebody comes from who visits this one, and its own at home. */
		Automatic,
		FirstGame,
		SecondGame,
	};

	/** How the player has the game's window and its picture. */
	struct FDisplayOptions
	{
		/** The game fills the display without a border (never the display's own full-screen mode); off, a window of WindowSize. */
		bool bFullScreen = false;
		/** The window's size the player chose; unset, the window is as the platform opens it. */
		FDisplaySize WindowSize;
		EViewWidth ViewWidth = EViewWidth::Window;
		EPixelShape Pixels = EPixelShape::Tall;
		EPictureArt Art = EPictureArt::Pixels;
		/** Shots, explosions and lights glow beyond themselves. */
		bool bGlow = false;
		/** And light up what is around them. */
		bool bLights = false;
		EScreenKind Screen = EScreenKind::Flat;
		/** How much of each game's levels is in sight: as it shows them, or as the other one shows its own. */
		ELike FirstCamera = ELike::FirstGame;
		ELike SecondCamera = ELike::SecondGame;
		EHud FirstHud = EHud::Automatic;
		EHud SecondHud = EHud::Automatic;
		/** The game stops while its window is not the one in use. */
		bool bPauseInBackground = true;
		/** The sound is heard while the window is not the one in use. */
		bool bSoundInBackground = false;

		bool operator==(const FDisplayOptions&) const = default;
	};

	/** What the player hears, by the first game's own numbers, whose sound is loudest at 255. */
	struct FSoundOptions
	{
		static constexpr int32 MostVolume = 240;

		int32 MusicVolume = 140;
		int32 EffectVolume = 180;
		/** As a Sound Blaster made it, with 8 bits at 22 kHz; off, as clean as the game's own samples allow. */
		bool bAsOnSoundCard = false;

		bool operator==(const FSoundOptions&) const = default;
	};

	/** How finely the ground of the first game's bonus stages is drawn: a colour for so many pixels side by side. */
	enum class EGroundDetail : uint8
	{
		Low,
		Medium,
		High,
	};

	/** Where the port does not play as the original does, or need not. What only pictures and sounds had wrong is mended at first, and what the player is asked can be declined; what play goes by is as it was. */
	struct FRules
	{
		/** On a wide screen all that is in sight is alive; off, only what the original's screen held, and the rest comes to life at its edges. */
		bool bAllInSightAwake = true;
		/** Music goes on where it was when a pause ends; off, it starts anew, as the original's does. */
		bool bMusicGoesOn = true;
		/** Games can be loaded in an episode's last level; off, that ends the game, as in the original. */
		bool bLoadsInLastLevel = false;
		/** The ground of the first game's bonus stages is shown as it is to the horizon; off, what lies around the player again and again. */
		bool bWholeGround = true;
		/** All of the first game's effects are heard from their start; off, a few of them are not in the later episodes. */
		bool bWholeEffects = true;
		/** The first game's songs go back to their own tempo after the fast feet; off, all to the same. */
		bool bSongKeepsTempo = true;
		/** Who loses a bonus stage of the first game is asked whether to try again; off, the game goes on with the next level. */
		bool bRetryBonusStages = true;
		/** The first game goes on from the very moment it was saved in, and shows that in its lists; off, from the start of the level with nothing, as in the original. */
		bool bWholeSaves = true;
		/** A game that is loaded in play goes on at once where it was saved in the same world; off, its level is announced and faded in like any other, as in the originals. */
		bool bInstantLoads = true;
		/** The first game's slow motion stays on until the player ends it; off, every level begins without it, as in the original. */
		bool bSlowMotionStays = false;
		/** The first game numbers its levels by the planet's place in the episode; off, by the planets the player came to, and a loaded game comes to its own once more. */
		bool bRightPlanetNumbers = false;
		/** Walls that one can walk behind are seen through, in both games. */
		bool bSeeThroughPassages = false;
		/** An arrow shows the way to the nearest enemy that is missing for the sums at a level's end, of which the second game has none. */
		bool bShowsEnemies = false;
		/** The same for items; in the second game for coins and gems. With both it is whatever is nearer. */
		bool bShowsItems = false;
		/** Arrows show the ways out of a level as soon as there is nothing else to show. */
		bool bShowsWaysOut = false;
		/** The clock of the first game's levels never runs out on the player; its bonus stages go on being short. */
		bool bEndlessLevelTime = false;
		/** In the first game down and the key to jump lead back down through bridges, platforms and floors that one jumps up through; off, it is a jump like any other. */
		bool bDropsThrough = false;
		/** What counts for the sums at the end of a level of the first game stays beaten or taken when a life is lost; off, all of it is back and the count begins anew, as in the original. */
		bool bKeepsProgress = false;
		/** The first game's weapons go on firing while the key is held. */
		EAutoFire AutoFire = EAutoFire::Off;
		/** The second game gives a life for a hundred gems; off, it only sounds so. */
		bool bLifeForGems = false;
		/** The second game's pepper leaves others alone; off, it turns some of them round, wherever they are. */
		bool bPepperAlone = false;
		/** It goes on snowing in the second game after a death. */
		bool bSnowGoesOn = false;
		/** Who dies with a flag in the second game loses it. */
		bool bFlagDrops = false;
		/** The edition for Christmas has every kind of party, not the treasure hunt alone. */
		bool bAllParties = false;

		FGuideWishes Guides() const { return {bShowsEnemies, bShowsItems, bShowsWaysOut}; }

		bool operator==(const FRules&) const = default;
	};

	/** Whose way everybody moves in each of the games, whichever they come from, whose weapons they carry, and which of these they always have. */
	struct FPlayStyles
	{
		EPlayStyle InFirstGame = EPlayStyle::FirstGame;
		EPlayStyle InSecondGame = EPlayStyle::SecondGame;
		EPlayStyle ArmsInFirstGame = EPlayStyle::FirstGame;
		EPlayStyle ArmsInSecondGame = EPlayStyle::SecondGame;
		/** Never run out; the others are had as the levels give them. */
		FArmSet EndlessInFirstGame;
		FArmSet EndlessInSecondGame;

		bool operator==(const FPlayStyles&) const = default;
	};

	/** The games whose story the player has come to the end of, without cheating. */
	struct FFinishedGames
	{
		bool bFirstGame = false;
		bool bSecondGame = false;

		bool AreAll() const { return bFirstGame && bSecondGame; }
		bool operator==(const FFinishedGames&) const = default;
	};

	/** What one of several players at one machine plays with. */
	enum class EControlSet : uint8
	{
		Keyboard,
		SecondKeyboard,
		/** The others follow. */
		FirstController,
	};
	inline constexpr int32 ControlSetCount = 2 + ControllerCount;
	constexpr EControlSet ControllerSet(int32 Controller)
	{
		return static_cast<EControlSet>(static_cast<int32>(EControlSet::FirstController) + Controller);
	}

	/** One of several players at one machine, as they were in the last game. */
	struct FLocalPlayer
	{
		static constexpr int32 RabbitCount = 4;
		static constexpr int32 FirstJazz = 3;

		/** Empty for one who has not played yet. */
		std::string Name;
		/** Jazz, Spaz, Lori or the Jazz of the first game. */
		int32 Rabbit = 0;
		/** As the second game has them, a byte for each of the four parts of a rabbit; 0 for those of the player's place. */
		uint32 Colours = 0;
		EControlSet Controls = EControlSet::Keyboard;
		/** One of the player's characters, by its folder's name, who plays like that rabbit. */
		std::string Own;

		bool operator==(const FLocalPlayer&) const = default;
	};

	/** What the player chooses for the second game alone, by its own numbers. */
	struct FSecondGameOptions
	{
		static constexpr int32 MostVolume = 128;
		static constexpr int32 MostPlayers = 4;

		int32 MusicVolume = 64;
		int32 EffectVolume = MostVolume;
		/** As the original makes it, at 22 kHz with eight voices that take each other's place; off, as clean as its samples allow. */
		bool bOriginalSound = false;
		/** Levels are as dark as they were made. */
		bool bAmbientLight = true;
		/** By the name of its file; empty for English. */
		std::string Language;
		/** For the second player at one keyboard. */
		FControlBindings SecondKeyboard = FControlBindings::SecondKeyboard();
		/** How many played last at this machine, and who they were. */
		int32 PlayerCount = 2;
		/** Somebody has chosen what they play with; until then the port does, by what there is. */
		bool bControlsChosen = false;
		std::array<FLocalPlayer, MostPlayers> Players{{{.Controls = EControlSet::Keyboard}, {.Rabbit = 1, .Controls = EControlSet::SecondKeyboard},
			{.Controls = EControlSet::FirstController}, {.Rabbit = 1, .Controls = ControllerSet(1)}}};

		bool operator==(const FSecondGameOptions&) const = default;
	};

	/** Everything the player chooses, kept between sessions. The systems read their options from it. */
	struct FPlayerSettings
	{
		FDisplayOptions Display;
		FSoundOptions Sound;
		EGroundDetail GroundDetail = EGroundDetail::High;
		FRules Rules;
		/** For who has finished both games to choose. */
		FPlayStyles Styles;
		FFinishedGames Finished;
		FSecondGameOptions SecondGame;
		FControlBindings Controls = FControlBindings::Defaults();
		EButtonNames ButtonNames = EButtonNames::Automatic;
		/** A controller shakes when whoever plays with it is hurt or something goes off beside them. */
		bool bVibration = true;
		FTouchOptions Touch;
		/** Whether a newer version is out is asked at each start. */
		bool bAsksForUpdates = true;
		Mods::FModOptions ModOptions;
		/** The edition played last, by its key: the port opens on it. Empty until one has been played. */
		std::string LastEdition;
		/** The folders the player pointed the port to (UTF-8), searched after its own Games folder. */
		std::vector<std::string> GameFolders;

		bool operator==(const FPlayerSettings&) const = default;
	};

	/** The settings as text, one "key = value" a line, every key in a fixed order, those at their defaults too. */
	CARROTUSCORE_API std::string WritePlayerSettings(const FPlayerSettings& Settings);

	/**
	 * The settings a text keeps: a key it lacks, or whose value it cannot read, takes its default; keys it does not know
	 * and lines that are not settings are passed over.
	 */
	CARROTUSCORE_API FPlayerSettings ReadPlayerSettings(std::string_view Text);
}
