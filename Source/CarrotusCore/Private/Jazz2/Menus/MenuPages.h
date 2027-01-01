#pragma once

#include "LinesPage.h"

#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	enum class EMainChoice : uint8
	{
		NewGame,
		LoadGame,
		HighScores,
		Options,
		Quit,
		/** Nobody has pressed a key for a while. */
		LeftAlone,
	};

	/** The game's title comes out of the dark, or out of white, stands until Enter or Escape is pressed, but not for long, and falls to pieces. */
	TScript<> ShowTitle(FMenus& Menus, bool bOutOfWhite);

	/** Line is the one that is chosen first, and then the one that was chosen last. */
	TScript<EMainChoice> RunMainPage(FMenus& Menus, int32& Line, bool bMayBeLeftAlone);

	/** A game that is about to begin. */
	struct FNewGame
	{
		struct FEntrant
		{
			FWho Who;
			/** As in FPlayer. */
			uint32 Colours = 0;
			std::string Name;
			/** What they play with, where there are several. */
			EControlSet Controls = EControlSet::Keyboard;
		};

		/** The file of its first level, and that of its episode; none for a level by itself. */
		std::string Level;
		std::string Episode;
		/** Whose episode it is where it is none of this game's, and has no level that this one knows of. */
		std::optional<EEdition> OtherGame;
		/** What a side level leads back to, where the game begins in one. */
		std::string LeftLevel;
		EGameMode Mode = EGameMode::Single;
		int32 Difficulty = 1;
		/** Roasts, gems or points with the flag, by the mode. */
		int32 Goal = 0;
		std::vector<FEntrant> Players;
	};

	/** Where an episode begins: the easiest game not at the castle's gate. */
	std::string BeginningOf(std::string FirstLevel, int32 Difficulty);

	/** All pages from the first to the last before a game; nothing where the player goes back from the first. */
	TScript<std::optional<FNewGame>> RunNewGame(FMenus& Menus);

	struct FChosenEpisode
	{
		/** Empty for one of the levels that belong to none. */
		std::string File;
		std::string Level;
		/** For another game's: whose, and File is what that one knows it by. */
		std::optional<EEdition> OtherGame;
		/** From a side level the way leads back to this one. */
		std::string LeftLevel;
		/** Level is where the player wants to begin, however hard the game is to be. */
		bool bIsStage = false;
	};
	TScript<std::optional<FChosenEpisode>> ChooseEpisode(FMenus& Menus);
	/** One of those by its place among them; there has to be one, and they outlive the page. */
	TScript<std::optional<std::size_t>> ChooseOtherEpisode(FMenus& Menus, const std::vector<FOtherEpisode>& Episodes);
	/** One of the levels the player has seen before; nothing where they go back, or have seen none. */
	TScript<std::optional<FChosenEpisode>> ChooseStage(FMenus& Menus);
	/** One of all levels in the game's folder, by its file. */
	TScript<std::optional<std::string>> ChooseOwnLevel(FMenus& Menus);
	TScript<std::optional<FWho>> ChooseCharacter(FMenus& Menus);
	TScript<std::optional<int32>> ChooseDifficulty(FMenus& Menus, FWho Who);
	/** Who they are and how they look, for a game of several. */
	TScript<std::optional<std::vector<FNewGame::FEntrant>>> ChoosePlayers(FMenus& Menus);
	/** Whom somebody at this machine plays. */
	FWho WhoOf(const FMenus& Menus, const FLocalPlayer& Player);

	struct FLoadChoice
	{
		std::optional<FSavedLevel> Game;
		/** The game is one of those that were saved in another edition, which is to be asked for it. */
		std::optional<EEdition> Elsewhere;
	};
	/** A saved game that is to go on; neither where the player goes back. Others are the editions with saved games of their own, to which a line leads. */
	TScript<FLoadChoice> RunLoadPage(FMenus& Menus, std::vector<EEdition> Others = {});
	/** Lets the player name a game and keep it; false where nothing was kept. */
	TScript<bool> RunSavePage(FMenus& Menus, FSavedLevel Game);

	TScript<> RunScoresPage(FMenus& Menus);
	/** The best of them, while nobody plays; whether somebody has pressed Escape. */
	TScript<bool> ShowScoresShortly(FMenus& Menus);
	/** Lets the player write their name beside a score that is good enough. */
	TScript<> EnterScore(FMenus& Menus, int32 Score);

	TScript<> RunHelpPage(FMenus& Menus);
	/** One of several games. */
	TScript<std::optional<EEdition>> ChooseGameOf(FMenus& Menus, std::string Header, std::vector<EEdition> Games);
	/** The original's options, and with them what the port lets the player choose. */
	TScript<> RunOptions(FMenus& Menus, bool bInPlay = false);

	/** Thanks the player and names those who made the game, until a key is pressed. The last that is seen of it. */
	TScript<> RunLeavingPage(FMenus& Menus);
}
