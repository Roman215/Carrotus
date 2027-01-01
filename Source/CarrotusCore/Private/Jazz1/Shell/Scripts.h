#pragma once

#include "Jazz1/Formats/Recording.h"
#include "Jazz1/Menus/GameChoice.h"
#include "Jazz1/Menus/PlanetScreen.h"
#include "LevelKeys.h"
#include "ShellParts.h"

#include <string>

namespace Carrotus::Jazz1
{
	/** The program from its start, or from its menus on, to its end. */
	TScript<> RunProgram(FShellParts& Shell, bool bShowsStart = true);
	/** An episode for somebody from another game, to whose menus they go back. */
	TScript<> RunVisit(FShellParts& Shell, FVisit Visit);

	/** Asks how many play, who they are and what they play with; nothing where they go back. */
	TScript<std::optional<FParty>> ChooseParty(FShellParts& Shell);

	/** One of the levels that were played before, on a map that Shell keeps for the landing; nothing where the player goes back. */
	TScript<std::optional<FGameChoice>> ChooseStage(FShellParts& Shell, EDifficulty Difficulty);
	/** What stands for them all: the planet one was on last. Nothing where there are none. */
	std::optional<FColouredPicture> PictureOfStages(const FShellParts& Shell);

	/** Shows a scene if the player's copy has it. Whether the player said yes, where it asks. */
	TScript<bool> ShowScene(FShellParts& Shell, std::string Name);

	/** Plays the game Shell has, level after level, until it is over or left. True where that was the player's wish. */
	TScript<bool> RunLevels(FShellParts& Shell);
	/** Plays all bonus stages, and shows the sums. */
	TScript<> RunBonusEpisode(FShellParts& Shell);

	/** Reads the level the game has come to, shows the way there, and plays it until it is over. */
	TScript<> PlayLevel(FShellParts& Shell, FComingLevel::EKind Kind);
	/** One of the players plays a bonus stage; Shell.Bonus tells how it ended. */
	TScript<> PlayBonusStage(FShellParts& Shell, int32 Stage, int32 Player);
	/** Plays a recording until it is over or a key is pressed. */
	TScript<> PlayRecording(FShellParts& Shell, FRecording Recording);
	TScript<> PlayRecordedStage(FShellParts& Shell, FRecording Recording);

	/** Asks for one of the player's saved games and takes it, in a level that stands still. False where they go back. */
	TScript<bool> LoadInPlay(FShellParts& Shell);
	TScript<> SaveInPlay(FShellParts& Shell);
	/** The game goes on as a saved one, whose place is found: from the moment it was saved in, or with a new player. */
	TScript<> TakeSavedGame(FShellParts& Shell, FSavedGame Saved, FGameCourse Coming);

	/** Lets the keys that stand for a volume do their work while they are held, and the one for the music. */
	void TurnVolumes(FShellParts& Shell, FLevelKeys& Keys);
	/** A level stands still until a key is pressed; what the player types meanwhile may be a cheat. */
	TScript<> PauseLevel(FShellParts& Shell);
	void StartSounds(FShellParts& Shell, const FPlayOutput& Output);
	/** What a character brings of the sounds that a level or a bonus stage has by these names; nothing where it brings none at all. */
	std::shared_ptr<const FSoundSet> SoundsOf(const FShellParts& Shell, const FHeroLook& Hero, std::span<const std::string> Names, std::span<const uint16> Rates);
}
