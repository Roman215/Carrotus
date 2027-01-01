#pragma once

#include "Episodes/LevelText.h"
#include "Library/Editions.h"

#include <optional>
#include <string>
#include <string_view>

namespace Carrotus::Episodes
{
	/** A level of one of the games by its file. */
	struct FGameLevel
	{
		EEdition Edition = EEdition::Jazz1;
		std::string File;

		bool operator==(const FGameLevel&) const = default;
	};

	/** `jazz1/level0.000`; nothing for a text that names none. */
	CARROTUSCORE_API std::optional<FGameLevel> ReadGameLevel(std::string_view Text);
	CARROTUSCORE_API std::string WriteGameLevel(const FGameLevel& Level);

	/** What a level's file says of the level, whichever game it is built from. */
	struct FLevelHead
	{
		/** The level of a game whose tiles, sky, music and things it has. */
		FGameLevel Model;
		/** Without any of the model's cells, or with all of them. */
		bool bBeginsEmpty = true;
		std::string Name;
		/** Another than the episode's list has behind it, by its file's name, or EndOfEpisode. */
		std::string Next;
		/** Where its secret way out leads. */
		std::string Secret;
		/** Only other levels' ways lead to it. */
		bool bIsSecret = false;

		bool operator==(const FLevelHead&) const = default;
	};

	inline constexpr std::string_view EndOfEpisode = "end";

	/** Nothing where a file names no level that there could be. */
	CARROTUSCORE_API std::optional<FLevelHead> ReadHead(const FLevelText& Text);
	/** Leaves out what goes without saying. */
	CARROTUSCORE_API void WriteHead(const FLevelHead& Head, FLevelText& Text);
}
