#include "Presentation/FrameRaster.h"

#include <algorithm>

namespace Carrotus
{
	void DrawQuads(const std::vector<FFrameQuad>& Quads, const FImageSheet& Sheet, FRaster& Raster)
	{
		constexpr uint8 UpperHalf = 0x80;
		std::fill(Raster.Numbers.begin(), Raster.Numbers.end(), uint8{0});
		for (const FFrameQuad& Quad : Quads)
		{
			const FPixelScale Scale = Quad.Scale;
			for (int32 Row = 0; Row < Quad.Box.Height; ++Row)
			{
				uint8* const Line = Raster.Numbers.data() + static_cast<std::size_t>((Quad.Box.Y + Row) * Raster.Width + Quad.Box.X);
				if (Quad.Ink.Keep == 0 && Quad.Ink.ClearFrom > Quad.Ink.ClearTo && Quad.MaskU == FFrameQuad::NoMask)
				{
					std::fill_n(Line, Quad.Box.Width, Quad.Ink.Set);
					continue;
				}
				const int32 SheetY = (Quad.V + Row) / Scale.Y;
				for (int32 Column = 0; Column < Quad.Box.Width; ++Column)
				{
					if (Quad.MaskU != FFrameQuad::NoMask
						&& Sheet.At((Quad.MaskU + Column) / Scale.X, (Quad.MaskV + Row) / Scale.Y) < UpperHalf)
					{
						continue;
					}
					const uint8 Number = Sheet.At((Quad.U + Column * Quad.StepU) / Scale.X, SheetY);
					if (!Quad.Ink.IsClear(Number))
					{
						Line[Column] = Quad.Ink.Of(Number);
					}
				}
			}
		}
	}
}
