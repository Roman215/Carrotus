#include "PlanetPicture.h"

#include "Jazz1/Menus/MenuArt.h"
#include "Jazz1/Picture/Shades.h"

namespace Carrotus::Jazz1
{
	FColouredPicture PictureOf(const FPlanet& Planet)
	{
		constexpr int32 Width = FMenuPictures::EpisodeWidth;
		constexpr int32 Height = FMenuPictures::EpisodeHeight;
		constexpr int32 Larger = 2;
		constexpr int32 Left = (Width - FPlanet::Width * Larger) / 2;
		constexpr int32 Top = (Height - FPlanet::SeenHeight * Larger) / 2;
		FColouredPicture Picture{Width, Height, std::vector<uint8>(static_cast<std::size_t>(Width * Height)), InFullShades(Planet.Colours)};
		// Its clear number is the dark around it.
		Picture.Colours[0] = {};
		for (int32 Y = 0; Y < FPlanet::SeenHeight * Larger; ++Y)
		{
			for (int32 X = 0; X < FPlanet::Width * Larger; ++X)
			{
				Picture.Pixels[static_cast<std::size_t>((Top + Y) * Width + Left + X)] = Planet.Pixels[static_cast<std::size_t>(Y / Larger * FPlanet::Width + X / Larger)];
			}
		}
		return Picture;
	}
}
