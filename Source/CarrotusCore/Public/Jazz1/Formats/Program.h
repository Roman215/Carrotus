#pragma once

#include "Foundation/Result.h"
#include "Foundation/Types.h"

#include <array>
#include <span>
#include <string>

namespace Carrotus::Jazz1
{
	/** What the game writes over its picture. */
	struct FPlayWords
	{
		std::string GetReady;
		std::string TimeUp;
		std::string BigGun;
		std::string Haha;
		std::string Awesome;
		std::string Abracadabra;
		std::string Demo;
		std::string Pause;
		std::string Time;
		std::string Enemies;
		std::string Items;
		std::string Perfect;
		std::string Score;
	};

	/** The words of the bonus stages. */
	struct FBonusWords
	{
		/** What stands before and after the number of gems to get. */
		std::string Get;
		std::string Gems;
		std::string TimeUp;
		std::string Pause;
		std::string Leave;
		std::string Demo;
	};

	/** The numbers of play the game keeps in its program rather than in its files. */
	struct FProgramTables
	{
		/** The way of the sparks around an invulnerable player: rows, columns, and quarters of a column. */
		std::array<int8, 256> SparkRows{};
		std::array<int8, 256> SparkColumns{};
		std::array<int8, 256> SparkShifts{};
		/** A circle of 16 pixels, in 128 steps. */
		std::array<int8, 128> Circle{};
		/** Steps a picture of the player's lasts, by speed. */
		std::array<uint16, 128> FrameSteps{};
		/** The animation a blast shows until an item gives another. */
		int16 BlastAnimation = 0;
		FPlayWords Words;
		FBonusWords BonusWords;
		/** The words to type in a pause, in capital letters. */
		std::array<std::string, 16> Cheats;
	};

	/** Reads them out of the game's program. */
	CARROTUSCORE_API TResult<FProgramTables> ReadProgramTables(std::span<const uint8> Program);
}
