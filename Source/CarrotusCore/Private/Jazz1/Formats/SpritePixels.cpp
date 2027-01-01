#include "Jazz1/Formats/SpritePixels.h"

#include "Jazz1/Formats/Sprites.h"

#include <algorithm>
#include <vector>

namespace Carrotus::Jazz1
{
	void FSpritePixels::ReadPlanes(FPackedFile& File, std::size_t PlaneSize, std::span<int16> Pixels)
	{
		const std::size_t Cells = std::min(Pixels.size() / PixelsPerColumn, PlaneSize);
		std::vector<uint8> Plane(PlaneSize);
		for (std::size_t Offset = 0; Offset < PixelsPerColumn; ++Offset)
		{
			File.Raw(Plane);
			for (std::size_t Cell = 0; Cell < Cells; ++Cell)
			{
				Pixels[Cell * PixelsPerColumn + Offset] = Plane[Cell] == ClearPixel ? FSprite::Clear : Plane[Cell];
			}
		}
	}

	void FSpritePixels::ReadMasked(FPackedFile& File, std::size_t MaskCount, std::size_t PlaneSize, std::span<int16> Pixels)
	{
		std::vector<uint8> Masks(MaskCount);
		File.Raw(Masks);
		const std::size_t Cells = std::min(Pixels.size() / PixelsPerColumn, MaskCount);
		std::vector<uint8> Plane(PlaneSize);
		for (std::size_t Offset = 0; Offset < PixelsPerColumn; ++Offset)
		{
			File.Raw(Plane);
			std::size_t Shown = 0;
			for (std::size_t Cell = 0; Cell < Cells; ++Cell)
			{
				if (Masks[Cell] == 0)
				{
					continue;
				}
				if ((Masks[Cell] >> Offset & 1) != 0 && Shown < Plane.size())
				{
					Pixels[Cell * PixelsPerColumn + Offset] = Plane[Shown];
				}
				++Shown;
			}
		}
	}
}
