#pragma once

#include "Foundation/Colour.h"
#include "Foundation/Result.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

namespace Carrotus
{
	class FGameFolder;
}

namespace Carrotus::Jazz1
{
	/** PLANET.www: what a world is called and what it looks like from afar. Its colours have 64 shades. */
	struct FPlanet
	{
		static constexpr int32 Width = 64;
		static constexpr int32 Height = 55;
		/** The rows below are nothing of the planet. */
		static constexpr int32 SeenHeight = 51;

		std::string Name;
		FColourSet Colours{};
		std::vector<uint8> Pixels;
	};

	CARROTUSCORE_API TResult<FPlanet> ReadPlanet(std::span<const uint8> Bytes);
	/** The file of a world's planet. */
	CARROTUSCORE_API std::string PlanetFile(int32 World);
	/** Nothing where the player's copy has none. */
	CARROTUSCORE_API std::optional<FPlanet> LoadPlanet(const FGameFolder& Folder, int32 World);
}
