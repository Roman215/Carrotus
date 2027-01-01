#include "Jazz1/Formats/PanelPictures.h"

#include "Jazz1/Formats/PackedFile.h"

#include <algorithm>

namespace Carrotus::Jazz1
{
	TResult<FPanelPictures> ReadPanelPictures(std::span<const uint8> Bytes)
	{
		constexpr std::size_t PanelSize = std::size_t{FPanelPictures::Width} * FPanelPictures::Height;
		constexpr std::size_t WeaponRoom = 0x800;
		constexpr std::size_t Columns = FPanelPictures::WeaponWidth / 4;

		std::vector<uint8> All(PanelSize + WeaponRoom * FPanelPictures::WeaponCount);
		FPackedFile File(Bytes);
		File.Packed(All);
		if (File.HasFailed())
		{
			return MakeError("the panel's pictures are damaged");
		}
		FPanelPictures Pictures;
		Pictures.Panel.assign(All.begin(), All.begin() + PanelSize);
		for (std::size_t Weapon = 0; Weapon < FPanelPictures::WeaponCount; ++Weapon)
		{
			// A row is kept as four parts, each every fourth pixel.
			for (std::size_t Pixel = 0; Pixel < std::size_t{FPanelPictures::WeaponWidth} * FPanelPictures::WeaponHeight; ++Pixel)
			{
				const std::size_t Row = Pixel / FPanelPictures::WeaponWidth;
				const std::size_t Across = Pixel % FPanelPictures::WeaponWidth;
				Pictures.Weapons.push_back(
					All[PanelSize + Weapon * WeaponRoom + Row * FPanelPictures::WeaponWidth + Across % 4 * Columns + Across / 4]);
			}
		}
		return Pictures;
	}
}
