#pragma once

#include "EpisodeList.h"
#include "GameParts.h"
#include "Jazz2/Formats/RecordingFile.h"
#include "Jazz2/Menus/MenuPages.h"
#include "Jazz2/Shell/Shell.h"

#include <string>
#include <vector>

namespace Carrotus::Jazz2
{
	/** A game as far as it outlasts its levels. */
	struct FGameCourse
	{
		/** The level that is played or comes next, and how; its Play is laid over that level's beginning where there is one. */
		FSavedLevel Now;
		/** A game that was saved goes on: what Now says of the players counts. */
		bool bGoesOn = false;
		/** It was loaded in play and is of the world that was played: its level takes over without a word. */
		bool bLoadsAtOnce = false;
		/** From a side level into the one that was left for it. */
		bool bReturns = false;
		/** The player tries this level alone: it begins at once and however often they like, and nothing comes after it. */
		bool bOneLevel = false;
		/** The players as they left the level before; none where they begin. */
		std::vector<FPlayer> Players;
		std::vector<EControlSet> Controls;

		static FGameCourse Of(const FNewGame& Game);
		static FGameCourse Of(FSavedLevel Game);
		static FGameCourse Of(const FRecording& Recording);
		static FGameCourse Of(const FStartAt& Start);
	};

	/** What comes after a game. */
	enum class EAfterLevels : uint8
	{
		MainMenu,
		NewGame,
		LeaveProgram,
	};

	/** From the start of the program to its end. */
	TScript<> RunProgram(FGameParts& Game, std::optional<FStartAt> StartAt);
	/** An episode for somebody from another game, to whose menus they go back. */
	TScript<> RunVisit(FGameParts& Game, FVisit Visit);
	/** Whether it was seen through to its end. One that is not there counts as seen. */
	TScript<bool> PlayFilm(FGameParts& Game, std::string Name);
	/** Whether it was seen through to its end. */
	TScript<bool> ShowMakersLogo(FGameParts& Game);

	/** One level after another, up to the game's end and the high scores. */
	TScript<EAfterLevels> RunLevels(FGameParts& Game, FGameCourse Course);
	TScript<> PlayRecording(FGameParts& Game, FRecording Recording);

	/** The level the course has come to is read and begins; false where it cannot be read. */
	TScript<bool> EnterLevel(FGameParts& Game, FGameCourse& Course);
	enum class ELevelLeft : uint8
	{
		Done,
		GameOver,
		/** All lives are lost, but the player goes on. */
		BeginsAgain,
		/** The course is that of another game, which was saved. */
		Loaded,
		MainMenu,
		NewGame,
		LeaveProgram,
	};
	/** Plays it until it is left. Its players press no keys but a recording's where there is one. */
	TScript<ELevelLeft> PlayLevel(FGameParts& Game, FGameCourse& Course, const FRecording* Recording = nullptr);

	/** What is seen while a level is read, with its name. */
	TScript<> ShowLoading(FGameParts& Game, const FSavedLevel& Coming);
	/** The first game's way to the world of the level that was read, for whoever goes it. True where the level then comes out of a white screen. */
	TScript<bool> TravelToLevel(FGameParts& Game, const FSavedLevel& Coming);
	/** Asks somebody without lives whether they go on. */
	TScript<bool> AskToContinue(FGameParts& Game, int32 Character);
	/** Tells that an episode is finished, and shows the next; false where the player leaves for the main menu. */
	TScript<bool> ShowNextEpisode(FGameParts& Game, FEpisodePicture Next);
}
