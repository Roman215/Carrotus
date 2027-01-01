#pragma once

#include "Jazz1/Formats/Planet.h"
#include "Library/GameFolder.h"

#include <optional>
#include <string>
#include <string_view>

namespace Carrotus
{
	/** A world of the second game, as whoever flies through the first one's stars comes upon it. */
	struct FWorldAfar
	{
		/** The same for all levels there. */
		std::string Key;
		Jazz1::FPlanet Planet;
	};

	/** The world that a tileset is of, whichever of its levels: a word that no other world has. */
	CARROTUSCORE_API std::string WorldOfTileset(std::string_view Tileset);

	/** Knows a planet for every level of the second game: the first game's own where both have the world, else one of the port's. */
	class FPlanets
	{
	public:
		FPlanets(FGameFolder InFirstGame, std::optional<FGameFolder> InHolidayHare) : FirstGame(std::move(InFirstGame)), HolidayHare(std::move(InHolidayHare)) {}

		/** By a level's tileset. A world that players have made for themselves is called as its level is. */
		CARROTUSCORE_API FWorldAfar Find(std::string_view Tileset, std::string_view LevelName) const;

	private:
		std::optional<Jazz1::FPlanet> OfFirstGame(std::string_view Tileset) const;

		FGameFolder FirstGame;
		std::optional<FGameFolder> HolidayHare;
	};
}
