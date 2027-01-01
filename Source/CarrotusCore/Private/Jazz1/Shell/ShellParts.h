#pragma once

#include "Dissolve.h"
#include "Episodes/OwnEpisode.h"
#include "Guests/DifficultyPictures.h"
#include "Guests/OpenAnnex.h"
#include "Guests/OpenGuest.h"
#include "Guests/OpenSecondHud.h"
#include "Guests/OtherEpisodes.h"
#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Bonus/BonusPicture.h"
#include "Jazz1/Menus/MenuHost.h"
#include "Jazz1/Menus/Menus.h"
#include "Jazz1/Menus/PlayWindow.h"
#include "Jazz1/Menus/StageMap.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Jazz1/Scene/ScenePlayer.h"
#include "Mods/Characters.h"
#include "PlayerFiles.h"
#include "Shell/Shakes.h"
#include "ShellInput.h"
#include "ShellSound.h"

#include <memory>

namespace Carrotus::Jazz1
{
	/** A game as far as it outlasts its levels. */
	struct FGameCourse
	{
		int32 Episode = 0;
		int32 World = 0;
		int32 Level = 0;
		/** The one that is played next. */
		int32 BonusStage = 0;
		bool bCheated = false;
		/** Where the player comes from, which outlasts a game: the way to another planet is shown. At first it is nowhere. */
		int32 WorldBefore = 0x50;
		FParty Party;
		/** An episode of the player's, whose worlds have numbers from Episodes::FirstOwnWorld on; nothing for the game's own. */
		std::shared_ptr<const Episodes::FOwnEpisode> Own;
		/** The player tries this level alone: it begins at once and however often they like, and nothing comes after it. */
		bool bOneLevel = false;
	};

	struct FLevelInPlay
	{
		FLevelInPlay(FPlayWorld InWorld, const FPlayArt& Art, int32 InPlayerCount)
			: World(std::move(InWorld)), PlayerCount(InPlayerCount), Picture(World, Art, InPlayerCount) {}

		FPlayWorld World;
		int32 PlayerCount;
		/** Characters of the player's own who are seen where Jazz would be. */
		std::array<std::shared_ptr<const FHeroLook>, FParty::Most> Heroes;
		/** Who plays it in Jazz's stead. */
		FShellGuests Guests;
		/** What it has of the second game's things; then nobody plays it without a guest. */
		std::shared_ptr<IAnnex> Annex;
		/** Show what each player has in place of the panel: all of them do, or none. */
		std::array<std::shared_ptr<IPlayHud>, FParty::Most> Huds;
		FPlayPicture Picture;
		FPlayOutput Output;
		FPlayWindow Window;
		std::shared_ptr<const FSong> Song;
		std::shared_ptr<const FSoundSet> Sounds;
		EMusicPace Pace = EMusicPace::Normal;
		/** The latest step of the shell was one of play. */
		bool bMoved = false;
		std::optional<FDissolve> Dissolve;

		bool HasWindow() const { return Window.Covered.Left <= Window.Covered.Right; }
		/** Puts the window, or what is left of the picture, in front of it. */
		void CoverPicture();
		bool HasPanel() const { return Huds.front() == nullptr; }
		/** Somebody else goes on with it from here. Guests have to enter a level before they play it. */
		void ChangeGuest(FPlayState& Play, int32 Player, std::shared_ptr<IGuest> NewGuest);
		void EnterGuests();
		void TakeAnnex(FPlayState& Play, std::shared_ptr<IAnnex> NewAnnex);
		/** Its things are where the level has them, or where they were in a moment that was saved. The guests have entered before. */
		void EnterAnnex(const FPlayState& Play, const FSavedMoment* Moment);
		std::array<IGuest*, FParty::Most> InPlay() const;
		void ChangeHero(FPlayState& Play, int32 Player, std::shared_ptr<const FHeroLook> NewHero);
		void ChangeHud(FPlayState& Play, int32 Player, std::shared_ptr<IPlayHud> NewHud);
		void Step(FPlayState& Play, const FPlayInput& Input);
	};

	struct FBonusInPlay
	{
		FBonusInPlay(FBonusWorld InWorld, const FBonusWords& Words) : World(std::move(InWorld)), Picture(World, Words) {}

		FBonusWorld World;
		FBonusState State;
		FBonusOutput Output;
		FBonusPicture Picture;
		EFloorDetail Detail = EFloorDetail::Ones;
		std::shared_ptr<const FSong> Song;
		std::shared_ptr<const FSoundSet> Sounds;
		/** Is heard in Jazz's stead. */
		std::shared_ptr<IGuest> Guest;
	};

	/** What the player sees. */
	enum class EShown : uint8
	{
		Menus,
		Scene,
		Level,
		BonusStage,
	};

	/** Everything the scripts of the shell work with. */
	class FShellParts final : public IMenuHost
	{
	public:
		FShellParts(EEdition InEdition, FGameFolder InFolder, FProgramTables InTables, FMenuArt InArt, FSoundSet InMenuSounds, IShellHost& InHost);
		FShellParts(const FShellParts&) = delete;
		FShellParts& operator=(const FShellParts&) = delete;

		void StartSound(EMenuSound Sound) override;
		void StartLevelSound(uint8 Number) override;
		FHighScores HighScores() override;
		void SetHighScores(const FHighScores& Scores) override;
		bool SaveHighScores() override;
		FSlots Slots() const override;
		std::optional<FSavedName> SavedGame(int32 Slot) override;
		std::string NameForNow() const override;
		std::shared_ptr<const FColouredPicture> PictureOfSaved(int32 Slot) override;

		/** The menus have the screen, and no key pressed for something else is theirs. */
		void ShowMenus();
		/** The same for windows alone, with nothing behind them. */
		void ShowWindows();
		/** Lets their music be heard, unless it or a scene's is. */
		void StartMenuMusic();
		void StartSong(std::string_view Name);
		/** Ends the menus' music, or a scene's. */
		void EndMusic();
		/** The sounds of the level or stage that is played from now on, or of the menus: the latest level's but for two. */
		void TakeSounds(std::shared_ptr<const FSoundSet> Sounds);
		void TakeMenuSounds();

		/** The volumes the player has turned are theirs from now on. */
		void KeepVolumes();
		/** What is held now does nothing in play until it is pressed again. */
		void ForgetPlayKeys();
		/** PlayKey's keys that one of them holds down. */
		uint32 KeysOf(int32 Player) const;
		FPlayInput InputOfPlay(bool bPauses) const;

		/** Fits all that is shown to the area there is for it, by the player's settings. */
		void FitToArea();
		/** As much of the level as the area shows. */
		void FitLevel();
		/** All that is in sight, or what the original's screen held: with more awake than that a recording goes another way. */
		bool IsAllAwake() const { return Rules().bAllInSightAwake && Level->World.Demo.empty(); }
		/** The player's copy of the second game, whose heroes can play this one too. */
		std::optional<FInstalledEdition> SecondGame() const;
		/** The player's own character that one of a party is, if there is one and it plays like the hero that one has. */
		const Mods::FCharacter* OwnOf(const FParty& Party, int32 Player) const;
		/** What such a character has in place of this game's own Jazz; nothing for whoever is he, or plays like another. */
		std::shared_ptr<const FHeroLook> HeroFor(const FParty& Party, int32 Player);
		/** The levels from now on are played by them, in the style the player has chosen; by Jazz where the player's copy of the second game is gone. */
		TScript<> TakeParty(FParty Party);
		/** Each of them plays from now on with what there is for them. */
		void TakeControls();
		/** The panel or the second game's HUD, as the player has chosen; none is the panel. */
		std::shared_ptr<IPlayHud> TakeHud(int32 Player);
		/** Reads all that a party needs of the second game, for the way into a level not to wait for it. */
		void ExpectParty(const FParty& Party);
		/** What the first of a party shows beside the choice of the difficulty; nothing for this game's own Jazz. */
		std::optional<FDifficultyPictures> DifficultiesOf(const FParty& Party);
		/** What the menus can offer besides this game. Read when it is first asked for. */
		const std::vector<FOtherEpisode>& OtherEpisodes();
		/** What the player has made, or a mod: as it is now. */
		std::vector<Episodes::FOwnEpisode> EpisodesOfPlayer() const;
		/** Stops everything for good: the game cannot go on. */
		TScript<> Fail(FError Error);

		const FRules& Rules() const { return Host.Settings().Rules; }

		const EEdition Edition;
		FGameFolder Folder;
		FProgramTables Tables;
		FMenuArt Art;
		IShellHost& Host;
		/** The player's own characters. */
		const Mods::FCast Cast;
		FPlayerFiles Files;
		FShellSound Sound;
		FMenus Menus;
		FShellInput Input;
		FShakes Shakes;

		/** What of the display there is for the game. */
		FDisplaySize Area{PictureWidth, PictureHeight};
		/** The pixels of all that is no level, and how many of them are seen side by side. */
		FPixelScale Scale;
		int32 Width = PictureWidth;
		EShown Shown = EShown::Menus;
		std::optional<FScenePlayer> Scene;
		std::unique_ptr<FLevelInPlay> Level;
		/** Counts up whenever a level has other images than before. */
		uint32 SheetsMade = 0;
		std::unique_ptr<FBonusInPlay> Bonus;
		bool bSlowMotion = false;
		/** Music plays that the menus or a scene have started. */
		bool bMusicPlays = false;

		FGameCourse Game;
		/** Who began the latest game. */
		FParty LastParty;
		/** What each of those plays with who play now. */
		std::vector<EControlSet> ControlsOfParty;
		FShellGuests Guests;
		/** Who plays a level for one of them. */
		TResult<std::shared_ptr<IGuest>> GuestIn(const FLevel& Of, int32 Player);
		/** The second game's things that a level has; nothing where there are none, or no copy of that game. */
		TResult<std::shared_ptr<IAnnex>> AnnexOf(const FLevel& Of);
		FPlayState Play;
		/** The moment of a saved game that the next level goes on from; nothing where it begins as ever. */
		std::shared_ptr<const FSavedMoment> Moment;
		/** That game was loaded in play and is of the world that was played: its level takes over without a word. */
		bool bLoadsAtOnce = false;
		/** What the latest level says is to be seen before it, which the original shows before the next. */
		std::string SceneBefore;
		/** Where the player has chosen a stage and is about to land. */
		std::unique_ptr<FStageMap> Map;

		bool bIsOver = false;
		std::optional<FError> Failure;

	private:
		Guests::FGuestGames& GamesOfGuests(const FInstalledEdition& Second);
		/** The first game's Jazz who plays as he does at home only has one where he is to meet the second game's things. */
		TResult<std::shared_ptr<IGuest>> GuestFor(const FParty& Party, int32 Player, bool bMeetsThings = false);
		std::shared_ptr<IPlayHud> HudFor(const FParty& Party, int32 Player);

		std::optional<Guests::FGuestGames> BothGames;
		/** By the characters' folders' names. */
		std::map<std::string, std::shared_ptr<const FHeroLook>> HeroLooks;
		/** Whoever has been read last for each player, whether they play or not. */
		FShellGuests LatestGuests;
		FParty LatestParty;
		std::array<std::shared_ptr<IPlayHud>, FParty::Most> LatestHuds;
		/** The player's own characters those were read for. */
		std::array<std::string, FParty::Most> OwnOfHuds;
		std::shared_ptr<const FSoundSet> MenuSounds;
		std::shared_ptr<const FSoundSet> LevelSounds;
		std::shared_ptr<const FSong> MenuSong;
		std::optional<std::vector<FOtherEpisode>> Others;
	};
}
