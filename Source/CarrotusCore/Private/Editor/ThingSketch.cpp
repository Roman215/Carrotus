#include "Editor/ThingSketch.h"

#include "Editor/NearestColour.h"
#include "Presentation/FrameLayout.h"

#include <algorithm>
#include <limits>
#include <map>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int16 Nothing = -1;
		/** So far from its cell a thing is looked for: the largest reach over several tiles. */
		constexpr int32 Reach = 5 * FKitTile::Size;
		constexpr int32 Span = 2 * Reach + FKitTile::Size;

		/** The frame as it would be if the thing were all there is, with nothing but its surroundings in sight. */
		FFrame Alone(const FFrame& Frame, const FSketchPlace& Place)
		{
			FFrame Shown;
			Shown.Width = Span;
			Shown.Height = Span;
			Shown.PartsOfPixel = Frame.PartsOfPixel;
			Shown.Colours = Frame.Colours;
			Shown.WholeSets = Frame.WholeSets;
			Shown.Layers = Frame.Layers;
			FFrameLayer& Layer = Shown.Layers[static_cast<std::size_t>(Place.Layer)];
			Layer = {.X = (Place.Cell.X * FKitTile::Size - Reach) * Frame.PartsOfPixel, .Y = (Place.Cell.Y * FKitTile::Size - Reach) * Frame.PartsOfPixel,
				.Window = {0, 0, Span, Span}};
			Shown.Items = Frame.Items;
			for (FFrameItem& Item : Shown.Items)
			{
				const bool bIsOfThings = Item.Layer == Place.Layer && (Item.Kind == EFrameItem::Fill || (Item.Kind == EFrameItem::Image && Item.Image >= Place.TileImages));
				if (!bIsOfThings)
				{
					// Its place among the others stays, as some are cut by the number of another.
					Item.Kind = EFrameItem::Fill;
					Item.Layer = static_cast<uint8>(Place.Layer);
					Item.Image = FFrameItem::None;
					Item.Source = {};
				}
			}
			return Shown;
		}
	}

	FKitPicture MakeKitPicture(std::span<const int16> Pixels, int32 Width, int32 X, int32 Y)
	{
		const auto Rows = static_cast<int32>(Pixels.size()) / Width;
		int32 Left = Width;
		int32 Right = -1;
		int32 Top = Rows;
		int32 Bottom = -1;
		std::array<bool, 256> Used{};
		bool bHasHoles = false;
		const auto At = [&](int32 Column, int32 Row) { return Pixels[static_cast<std::size_t>(Row * Width + Column)]; };
		for (int32 Row = 0; Row < Rows; ++Row)
		{
			for (int32 Column = 0; Column < Width; ++Column)
			{
				if (At(Column, Row) >= 0)
				{
					Left = std::min(Left, Column);
					Right = std::max(Right, Column);
					Top = std::min(Top, Row);
					Bottom = Row;
					Used[static_cast<std::size_t>(At(Column, Row))] = true;
				}
			}
		}
		FKitPicture Picture;
		if (Right < Left)
		{
			return Picture;
		}
		const auto Free = std::ranges::find(Used, false);
		const auto Clear = static_cast<uint8>(Free != Used.end() ? Free - Used.begin() : 0);
		Picture = {.X = X + Left, .Y = Y + Top, .Width = Right - Left + 1, .Height = Bottom - Top + 1};
		Picture.Pixels.reserve(static_cast<std::size_t>(Picture.Width) * static_cast<std::size_t>(Picture.Height));
		for (int32 Row = Top; Row <= Bottom; ++Row)
		{
			for (int32 Column = Left; Column <= Right; ++Column)
			{
				const int16 Number = At(Column, Row);
				bHasHoles = bHasHoles || Number < 0;
				Picture.Pixels.push_back(Number < 0 ? Clear : static_cast<uint8>(Number));
			}
		}
		if (bHasHoles)
		{
			Picture.Clear = Clear;
		}
		return Picture;
	}

	FKitPicture SketchThing(const FFrame& Frame, const FImageSheet& Sheet, const FSketchPlace& Place)
	{
		FFrameLayout Layout;
		const FFrame Shown = Alone(Frame, Place);
		Layout.LayOut(Shown, nullptr, 1.0, Sheet, {});
		std::vector<int16> Pixels(static_cast<std::size_t>(Span) * Span, Nothing);
		std::map<std::pair<uint8, uint8>, uint8> OfOthers;
		for (const FFrameQuad& Quad : Layout.AllQuads())
		{
			const bool bOneColour = Quad.Ink.Keep == 0 && Quad.Ink.ClearFrom > Quad.Ink.ClearTo;
			for (int32 Pixel = 0; Pixel < Quad.Box.Width * Quad.Box.Height; ++Pixel)
			{
				const int32 Column = Pixel % Quad.Box.Width;
				const int32 Row = Pixel / Quad.Box.Width;
				const uint8 Found = bOneColour ? uint8{0} : Sheet.At(Quad.U + Column * Quad.StepU, Quad.V + Row);
				if (Quad.Ink.IsClear(Found))
				{
					continue;
				}
				uint8 Number = Quad.Ink.Of(Found);
				if (Quad.Ink.Colours != 0)
				{
					const auto [Known, bIsNew] = OfOthers.try_emplace({Quad.Ink.Colours, Number}, uint8{0});
					if (bIsNew)
					{
						Known->second = NearestColour(Shown.Colours.front(), Shown.Colours[Quad.Ink.Colours][Number]);
					}
					Number = Known->second;
				}
				Pixels[static_cast<std::size_t>((Quad.Box.Y + Row) * Span + Quad.Box.X + Column)] = Number;
			}
		}
		return MakeKitPicture(Pixels, Span, -Reach, -Reach);
	}
}
