#pragma once

#include "Episodes/OwnEpisode.h"
#include "Jazz2/Formats/AnimationLibrary.h"
#include "Jazz2/Formats/DataLibrary.h"
#include "Jazz2/Formats/LanguageFile.h"
#include "Jazz2/Formats/LevelFile.h"
#include "Jazz2/Formats/ProgramTables.h"
#include "Jazz2/Play/Game.h"
#include "Library/GameFolder.h"
#include "Library/GameLibrary.h"

#include <functional>
#include <memory>
#include <string>
#include <string_view>

namespace Carrotus::Jazz2
{
	/** The player's copy of the game: what everything in it is made with, read once at its start. */
	struct FGameFiles
	{
		EEdition Edition = EEdition::Jazz2;
		FGameFolder Folder;
		FProgramTables Tables;
		FAnimationLibrary Animations;
		FDataLibrary Data;
		FLanguageFile Words;
		/** The language's name as its file has it, in small letters. */
		std::string Language;
		/** Out of the player's copy of the first game, if there is one. */
		std::shared_ptr<const FFirstJazz> FirstJazz;
		/** Those that players have made, as they are when it is asked; the shell knows where they lie. */
		std::function<std::vector<Episodes::FOwnEpisode>()> OwnEpisodes;
		/** The player's other editions, from which their levels can have things. */
		std::function<std::optional<FInstalledEdition>(EEdition Edition)> Others;

		static constexpr std::string_view English = "english";
		bool IsEnglish() const { return Language == English; }

		static TResult<FGameFiles> Open(const FInstalledEdition& Installed, std::string_view Language);
		struct FSpoken
		{
			/** The language's file, as in Language. */
			std::string File;
			/** What it calls itself. */
			std::string Name;
		};
		/** The languages it can speak: those the game was made in first, in its own order. */
		std::vector<FSpoken> Languages() const;
		/** Speaks another language from now on; nothing changes where it cannot. */
		std::optional<FError> Speak(std::string_view Language);

		/** The own episode that a name is of, or of a level in; nothing for a name of the game's own, and for one that is gone. */
		std::optional<Episodes::FOwnEpisode> OwnEpisode(std::string_view Name) const;
		/** One of the game's levels, or of an own episode. */
		TResult<FLevelFile> ReadLevel(std::string_view Name) const;
		/** What a level is played with. Setup has all but the level and what belongs to it. */
		TResult<FPlayWorld> MakeWorld(FLevelFile Level, FPlaySetup Setup) const;
		TResult<FPlayWorld> LoadLevel(std::string_view Name, FPlaySetup Setup) const;
	};

	/** What a level calls itself; nothing for one that cannot be read. */
	std::string NameOfLevel(const FGameFiles& Files, std::string_view Level);

	/** A name as the game's own files have it, with the ending it may lack. */
	std::string WithEnding(std::string_view Name, std::string_view Ending);
	/** The part before the ending, in small letters: two names of one level are the same then. */
	std::string LevelKey(std::string_view Name);
}
