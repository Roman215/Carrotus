#include "Editor/Drawing.h"

#include "Episodes/SecondLevel.h"

#include <algorithm>

namespace Carrotus::Editor
{
	namespace
	{
		std::vector<uint32> Fitted(const std::vector<uint32>& From, int32 WasAcross, int32 WasHigh, int32 Across, int32 Height)
		{
			std::vector<uint32> To(static_cast<std::size_t>(Across) * static_cast<std::size_t>(Height));
			const int32 Rows = From.empty() ? 0 : std::min(WasHigh, Height);
			for (std::ptrdiff_t Row = 0; Row < Rows; ++Row)
			{
				std::copy_n(From.begin() + Row * WasAcross, std::min(WasAcross, Across), To.begin() + Row * Across);
			}
			return To;
		}
	}

	void Resize(FDrawing& Drawing, std::size_t Index, int32 Width, int32 Height)
	{
		FTileLayer& Layer = Drawing.Layers[Index];
		if (Index == Drawing.Play)
		{
			Drawing.Things = Fitted(Drawing.Things, Layer.Width, Layer.Height, Width, Height);
		}
		const int32 Across = Episodes::CellsKept(Width, Layer.bRepeatsX);
		Layer.Tiles = Fitted(Layer.Tiles, Layer.Across, Layer.Height, Across, Height);
		Layer.Width = Width;
		Layer.Height = Height;
		Layer.Across = Across;
	}
}
