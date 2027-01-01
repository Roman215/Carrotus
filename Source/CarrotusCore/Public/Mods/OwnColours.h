#pragma once

#include "Foundation/Colour.h"
#include "Mods/GamePicture.h"

#include <map>
#include <span>

namespace Carrotus::Mods
{
	class FModFiles;

	/** Colours of files for pictures that their game does not have: they get numbers that none of the pictures uses, to be seen through a set of colours of their own. */
	class FOwnColours
	{
	public:
		/** Finds what the files for some pictures show beyond the colours those are painted in. Any number of times, for all that are seen together. */
		CARROTUSCORE_API void Collect(const FModFiles& Files, std::span<const FGamePicture> Pictures);
		/**
		 * Gives a number to each out of these; where there are fewer, colours that are much alike become one. They go from light to dark
		 * along every row of so many numbers, as the games have their shades: flashes and glass keep of a number only its place there.
		 */
		CARROTUSCORE_API void Settle(FColourNumbers Free, std::size_t ShadesInRow = 16);

		/** Lets the pictures be painted in them too. */
		CARROTUSCORE_API void GiveTo(std::span<FGamePicture> Pictures) const;
		/** A game's colours with these at their numbers. */
		CARROTUSCORE_API FColourSet In(FColourSet Game) const;
		/** The same at numbers so much higher. */
		CARROTUSCORE_API FOwnColours Moved(std::size_t By) const;
		/** The same in the 64 shades of the first game. */
		CARROTUSCORE_API FOwnColours InSixtyFour() const;
		const FColourNumbers& AtNumbers() const { return Numbers; }
		const FColourSet& Seen() const { return Colours; }

	private:
		/** Colours, and how often they are seen. */
		using FSeen = std::map<FColour, int64>;
		/** Those of a picture's files that neither it nor any other to be painted has. */
		FSeen NewIn(const FModFiles& Files, const FGamePicture& Picture) const;

		FSeen Wanted;
		/** Those that the pictures have already. */
		FColourNumbers Taken;
		FColourNumbers Numbers;
		FColourSet Colours{};
	};
}
