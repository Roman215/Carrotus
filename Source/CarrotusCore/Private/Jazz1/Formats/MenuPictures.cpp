#include "Jazz1/Formats/MenuPictures.h"

#include "Jazz1/Formats/PackedFile.h"

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::size_t PageSize = std::size_t{FMenuPictures::PageWidth} * FMenuPictures::PageHeight;
		constexpr std::size_t EpisodeSize = std::size_t{FMenuPictures::EpisodeWidth} * FMenuPictures::EpisodeHeight;

		FColourSet ReadColours(FPackedFile& File)
		{
			std::array<uint8, 3 * std::tuple_size_v<FColourSet>> Shades{};
			File.Packed(Shades);
			FColourSet Colours;
			for (std::size_t Index = 0; Index < Shades.size(); ++Index)
			{
				Colours[Index / 3][Index % 3] = Shades[Index];
			}
			return Colours;
		}

		std::vector<uint8> ReadPixels(FPackedFile& File, std::size_t Size)
		{
			std::vector<uint8> Pixels(Size);
			File.Packed(Pixels);
			return Pixels;
		}

		FMainMenuPictures ReadMainMenu(FPackedFile& File)
		{
			FMainMenuPictures Menu;
			Menu.Colours = ReadColours(File);
			Menu.Plain = ReadPixels(File, PageSize);
			Menu.Lit = ReadPixels(File, PageSize);
			return Menu;
		}
	}

	TResult<FMenuPictures> ReadMenuPictures(std::span<const uint8> Bytes)
	{
		FPackedFile File(Bytes);
		FMenuPictures Pictures;
		Pictures.Usual = ReadMainMenu(File);
		Pictures.Christmas = ReadMainMenu(File);
		Pictures.Difficulties.Colours = ReadColours(File);
		Pictures.Difficulties.Page = ReadPixels(File, PageSize);
		Pictures.EpisodeColours = ReadColours(File);
		for (std::vector<uint8>& Episode : Pictures.Episodes)
		{
			Episode = ReadPixels(File, EpisodeSize);
		}
		if (File.HasFailed())
		{
			return MakeError("the menu's pictures are damaged");
		}
		return Pictures;
	}
}
