#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>

namespace Carrotus::Jazz2
{
	/** A kind of gem runs through these of the level's colours, from one to the next. */
	using FGemColours = std::array<uint8, 5>;

	/** Whence the balls of the makers' logo are seen and lit at one time of it. */
	struct FLogoKey
	{
		using FPlace = std::array<float, 3>;

		/** Since the start, in the logo's own steps of 15 milliseconds. */
		int32 Time = 0;
		/** The balls begin to whirl on the way here. */
		bool bWhirls = false;
		/** Degrees about each axis. */
		FPlace Turn{};
		FPlace Eye{};
		FPlace Light{};
	};

	/** How the game tunes music that comes from the Amiga, .mod. */
	struct FAmigaTuning
	{
		/** The length of a wave for each note from the lowest up, as the Amiga counts it. */
		std::array<uint16, 85> Periods{};
		/** Values a second of a sample's middle note, by the number the sample is tuned with. */
		std::array<uint16, 16> Rates{};
	};

	/** The numbers the game keeps in its program rather than in its files. */
	struct FProgramTables
	{
		/** Every step's luck is dealt from it. */
		std::array<uint8, 256> Luck{};
		std::array<FGemColours, 4> Gems{};
		/** Words that stand in no language's file: what follows a number of coins that are missing, and what starts a race. */
		std::string More;
		std::string Go;
		/** What a player can type while they play, in the order of ECheat. */
		static constexpr std::size_t CheatCount = 25;
		std::array<std::string, CheatCount> Cheats;

		/** What the program calls its version. */
		std::string Version;
		/** The edition for Christmas has menus of its own: it snows in them, and some offer less. */
		bool bIsForChristmas = false;
		/** The library's name for the picture before the menus. */
		std::string TitlePicture;
		/** Stands over the main page; empty for nothing. */
		std::string Headline;
		/** The sounds of the menus' keys: one of them for each, by luck. */
		std::array<int32, 8> MenuSounds{};
		/** Typed over the episodes, it opens them all. */
		std::string EpisodeWord;
		/** What the menus say in every language alike. */
		std::string SelectLevel;
		std::string StandardLevel;
		std::string CustomLevel;
		/** Those who hold the high scores at first, from the best down. */
		static constexpr std::size_t ScoreCount = 20;
		std::array<std::string, ScoreCount> ScoreNames;
		/** The levels that came with any of the game's editions, by their files. */
		static constexpr std::size_t GameLevelCount = 67;
		std::array<std::string, GameLevelCount> GameLevels;
		/** The languages the game was made in: their files, without an ending, and what they call themselves. */
		static constexpr std::size_t LanguageCount = 7;
		std::array<std::string, LanguageCount> LanguageFiles;
		std::array<std::string, LanguageCount> LanguageNames;
		std::array<FLogoKey, 5> LogoKeys{};
		/** How bright the credits are, of 32, by how many rows their edge is away. */
		std::array<uint8, 33> CreditsFade{};
		FAmigaTuning AmigaTuning;
	};

	/** Reads them out of the game's program. */
	CARROTUSCORE_API TResult<FProgramTables> ReadProgramTables(std::span<const uint8> Program);
}
