#include "Jazz1/Formats/Planet.h"

#include "Jazz1/Formats/PackedFile.h"

namespace Carrotus::Jazz1
{
	std::string PlanetFile(int32 World)
	{
		const std::string Number = std::to_string(World);
		return "PLANET." + std::string(Number.size() < 3 ? 3 - Number.size() : 0, '0') + Number;
	}

	TResult<FPlanet> ReadPlanet(std::span<const uint8> Bytes)
	{
		constexpr std::size_t HeadSize = 2;

		FPackedFile File(Bytes, HeadSize);
		FPlanet Planet;
		Planet.Name.resize(File.U8());
		File.Raw(std::span(reinterpret_cast<uint8*>(Planet.Name.data()), Planet.Name.size()));
		for (FColour& Colour : Planet.Colours)
		{
			File.Raw(Colour);
		}
		Planet.Pixels.resize(std::size_t{FPlanet::Width} * FPlanet::Height);
		File.Raw(Planet.Pixels);
		if (File.HasFailed())
		{
			return MakeError("the planet is damaged");
		}
		return Planet;
	}
}
