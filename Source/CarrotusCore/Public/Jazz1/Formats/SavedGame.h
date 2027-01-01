#pragma once

#include "Foundation/Result.h"
#include "Jazz1/Formats/SavedMoment.h"
#include "Jazz1/Formats/SavedName.h"
#include "Jazz1/Play/Hero.h"
#include "Jazz1/Play/PlayState.h"

#include <span>
#include <string>
#include <vector>

namespace Carrotus::Jazz1
{
	/** The level of an own episode that a game was saved in, by their files' names, and what the level was then. */
	struct FSavedPlace
	{
		std::string Episode;
		std::string Level;
		uint32 Sum = 0;

		bool operator==(const FSavedPlace&) const = default;
	};

	/**
	 * SAVE.n: in the original a game goes on at the start of the level it was saved in, with a new player: three lives, no points,
	 * no ammunition. So this is all there was to one; the port keeps the moment too.
	 */
	struct FSavedGame
	{
		static constexpr std::size_t MostLetters = 16;
		/** The original's. */
		static constexpr int32 SlotCount = 4;

		/** Capital letters, digits and spaces. The original keeps sixteen of them; one that the port has made up may have more, which are kept behind. */
		std::string Name;
		int16 World = 0;
		int16 Level = 0;
		EDifficulty Difficulty = EDifficulty::Medium;
		/** Which one the game was begun in, from 0 on. */
		int16 Episode = 0;
		/** Of FPlayState. */
		int16 Worlds = 0;
		/** The next one of the bonus stages. */
		int16 BonusStage = 0;
		/** Cheats were used: the end is another. */
		bool bCheated = false;
		/** Where the level starts, as the level itself has it: four pixels to a column. */
		int16 StartColumn = 0;
		int16 StartY = 0;
		/** Kept behind what the original reads, and only where it is not Jazz alone. */
		FParty Party;
		/** Behind that as well. There is none in the original's own files. */
		std::shared_ptr<const FSavedMoment> Moment;
		bool bNameIsMadeUp = false;
		/** Counts instead of World and Level where it names an episode. */
		FSavedPlace Place;
	};

	CARROTUSCORE_API std::string SaveFile(int32 Slot);
	/** The name of a saved game, or an error where the menus would call the place empty. */
	CARROTUSCORE_API TResult<FSavedName> ReadSavedName(std::span<const uint8> Bytes);
	CARROTUSCORE_API TResult<FSavedGame> ReadSavedGame(std::span<const uint8> Bytes);
	/** The numbers are hidden among others that Seed makes. */
	CARROTUSCORE_API std::vector<uint8> WriteSavedGame(const FSavedGame& Game, uint32 Seed);
}
