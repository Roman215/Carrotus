#include "MenuLight.h"

namespace Carrotus::Jazz2
{
	void FMenuLight::Step(FFrameView& View, std::span<const FMenuLamp> Lamps)
	{
		constexpr uint8 FootLight = 0x6e;
		Fit(View.Window.Width, View.Window.Height, Day);
		for (int32 Column = 0; Column <= LastColumn; ++Column)
		{
			At(Column, View.Window.Height / CellSize + Margin) = FootLight;
		}
		for (int32 Row = 0; Row <= LastRow; ++Row)
		{
			for (int32 Column = 0; Column <= LastColumn; ++Column)
			{
				uint8& Cell = At(Column, Row);
				Cell = static_cast<uint8>(Cell / 2 + Day / 2);
			}
		}
		for (const FMenuLamp& Lamp : Lamps)
		{
			Add(Lamp);
		}
		Blur();
		Show(View);
	}

	void FMenuLight::Add(const FMenuLamp& Lamp)
	{
		constexpr int32 Reach = 0x32;
		constexpr int32 FurthestAside = 0x3f;
		constexpr int32 FurthestDown = 0xff;
		constexpr int32 PixelBits = 16;
		if (Lamp.Kind == FMenuLamp::EKind::Disc)
		{
			constexpr int32 DiscLight = 0x6e;
			const auto Nearest = [](int32 Place) { return (Place + CellSize / 2) / CellSize + Margin; };
			EachInDisc(Nearest(Lamp.X), Nearest(Lamp.Y), 1, [](int32 Cell) { return (Cell + DiscLight) / 2; });
			return;
		}
		const bool bGlows = Lamp.Kind == FMenuLamp::EKind::Glow;
		const int32 Brightest = bGlows ? Day + Lamp.Size : 0x52;
		const int32 AsideBits = PixelBits + 1 + (bGlows ? 0 : Lamp.Size / 2);
		const int32 DownBits = bGlows ? PixelBits + 1 : PixelBits - 1 + (Lamp.Kind == FMenuLamp::EKind::Spot ? Lamp.Size : 0);
		const auto Away = [](int32 Cell, int32 Place, int32 Bits) { return (((Cell - Margin) * CellSize - Place) << PixelBits) >> Bits; };
		for (int32 Row = 0; Row <= LastRow; ++Row)
		{
			const int32 Down = Away(Row, Lamp.Y, DownBits);
			for (int32 Column = 0; std::abs(Down) < FurthestDown && Column <= LastColumn; ++Column)
			{
				const int32 Aside = Away(Column, Lamp.X, AsideBits);
				const int32 Far = (Aside * Aside + Down * Down) >> 6;
				if (std::abs(Aside) <= FurthestAside && Far < Reach)
				{
					uint8& Cell = At(Column, Row);
					const int32 Lit = Cell + (Reach - Far) / 2;
					Cell = static_cast<uint8>(Lit < Day ? Day : std::min(Lit, Brightest));
				}
			}
		}
	}
}
