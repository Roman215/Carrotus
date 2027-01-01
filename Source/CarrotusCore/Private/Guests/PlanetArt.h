#pragma once

#include "Foundation/Types.h"

#include <span>
#include <string_view>

namespace Carrotus::Guests
{
	/** A world of the second game from afar, painted for the port in the manner of the first game's planets, and as large as those. */
	struct FPlanetArt
	{
		std::string_view Name;
		/** The first numbers', red, green and blue in 64 shades. */
		std::span<const uint8> Colours;
		/** Its rows of colour numbers in a zlib stream. */
		std::span<const uint8> Pixels;
	};

	extern const FPlanetArt BeachoniusPlanet;
	extern const FPlanetArt CarrotusPlanet;
	extern const FPlanetArt CastellusPlanet;
	extern const FPlanetArt ColoniusPlanet;
	extern const FPlanetArt DamnatiusPlanet;
	extern const FPlanetArt EasterionPlanet;
	extern const FPlanetArt GroovionPlanet;
	extern const FPlanetArt InfernicusPlanet;
	extern const FPlanetArt LabrattusPlanet;
	extern const FPlanetArt SpookulusPlanet;
	extern const FPlanetArt SuburbiusPlanet;
	/** Of a world nobody has seen before. */
	extern const FPlanetArt UnknownPlanet;
}
