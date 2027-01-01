#include "Editor/KitImages.h"

#include "Editor/NearestColour.h"
#include "Editor/Ui/UiPainter.h"

#include <algorithm>
#include <numeric>

namespace Carrotus::Editor
{
	namespace
	{
		FKitImages::FImage Put(FImageSheet& Sheet, const FKitPicture& Picture, uint8 Colours = UiColours::Kit)
		{
			if (!Picture.IsThere())
			{
				return {};
			}
			FInk Ink = Picture.Clear ? FInk::Clearing(*Picture.Clear) : FInk{};
			Ink.Colours = Colours;
			return {Sheet.Add(Picture.Width, Picture.Height, Picture.Pixels), Ink};
		}

		uint8 SeenFromAfar(const FKit& Kit, const FKitTile& Tile)
		{
			std::array<int32, 3> Sum{};
			for (const uint8 Pixel : Tile.Picture.Pixels)
			{
				const FColour& Colour = Tile.Picture.Clear == Pixel ? Kit.Sky.front() : Kit.Colours[Pixel];
				std::transform(Sum.begin(), Sum.end(), Colour.begin(), Sum.begin(), std::plus<>());
			}
			FColour Middle{};
			const auto Count = static_cast<int32>(std::max<std::size_t>(Tile.Picture.Pixels.size(), 1));
			std::ranges::transform(Sum, Middle.begin(), [Count](int32 Each) { return static_cast<uint8>(Each / Count); });
			return NearestColour(Kit.Colours, Middle);
		}
	}

	FKitImages::FKitImages(FImageSheet& InSheet, const FKit& Kit) : Sheet(InSheet)
	{
		constexpr std::size_t TileArea = std::size_t{FKitTile::Size} * FKitTile::Size;
		Sheet.Expect(Kit.Tiles.size() * TileArea * 2);
		std::vector<uint8> Bits(TileArea);
		int32 WholeSolid = FFrameItem::None;
		for (const FKitTile& Tile : Kit.Tiles)
		{
			Tiles.push_back(Tile.bIsBlank ? FImage{} : Put(Sheet, Tile.Picture));
			FromAfar.push_back(SeenFromAfar(Kit, Tile));
			const bool bIsWhole = std::ranges::all_of(Tile.Solid, [](uint32 Row) { return Row == ~uint32{0}; });
			if (std::ranges::all_of(Tile.Solid, [](uint32 Row) { return Row == 0; }))
			{
				Solids.push_back(FFrameItem::None);
				continue;
			}
			if (bIsWhole && WholeSolid != FFrameItem::None)
			{
				Solids.push_back(WholeSolid);
				continue;
			}
			for (std::size_t Place = 0; Place < TileArea; ++Place)
			{
				Bits[Place] = static_cast<uint8>(Tile.Solid[Place / FKitTile::Size] >> Place % FKitTile::Size & 1);
			}
			Solids.push_back(Sheet.Add(FKitTile::Size, FKitTile::Size, Bits));
			WholeSolid = bIsWhole ? Solids.back() : WholeSolid;
		}
		// Of like height side by side they fill the sheet with less waste.
		std::vector<std::size_t> Order(Kit.Things.size());
		std::iota(Order.begin(), Order.end(), std::size_t{0});
		std::ranges::stable_sort(Order, {}, [&Kit](std::size_t Index) { return Kit.Things[Index].Picture.Height; });
		std::ranges::for_each(Order, [this, &Kit](std::size_t Index) { Thing(Kit.Things[Index]); });
		MapImage = Sheet.Add(MapWidth, MapHeight, std::vector<uint8>(static_cast<std::size_t>(MapWidth) * MapHeight));
	}

	uint8 FKitImages::SetOf(const std::shared_ptr<const FColourSet>& Colours)
	{
		if (Colours == nullptr)
		{
			return UiColours::Kit;
		}
		const auto Known = std::ranges::find_if(OtherColours, [&Colours](const std::shared_ptr<const FColourSet>& Each) { return *Each == *Colours; });
		const auto Set = static_cast<uint8>(UiColours::Pictures + (Known - OtherColours.begin()));
		if (Known == OtherColours.end())
		{
			OtherColours.push_back(Colours);
		}
		return Set;
	}

	const FKitImages::FImage& FKitImages::Thing(const FThingKind& Kind)
	{
		const auto [Known, bIsNew] = Things.try_emplace(&Kind);
		if (bIsNew)
		{
			Known->second = Put(Sheet, Kind.Picture, SetOf(Kind.Colours));
		}
		return Known->second;
	}

	void FKitImages::ShowColours(FUiPainter& Painter) const
	{
		for (std::size_t Index = 0; Index < OtherColours.size(); ++Index)
		{
			Painter.UseColours(UiColours::Pictures + Index, *OtherColours[Index]);
		}
	}

	int32 FKitImages::TilesPerPixel(const FTileLayer& Layer)
	{
		return std::max({1, (Layer.Width + MapWidth - 1) / MapWidth, (Layer.Height + MapHeight - 1) / MapHeight});
	}

	void FKitImages::DrawMap(const FKit& Kit, const FDrawing& Drawing)
	{
		const FTileLayer& Layer = Drawing.PlayLayer();
		const int32 Every = TilesPerPixel(Layer);
		// Behind it all is what the farthest layer has most of, or the sky as high up as it is there.
		std::array<int32, 256> Counts{};
		if (Drawing.Layers.size() > Drawing.Play + 1)
		{
			for (const uint32 Tile : Drawing.Layers.back().Tiles)
			{
				if (const auto Number = static_cast<std::size_t>(Kit.NumberOf(Tile)); Number < Kit.Tiles.size() && !Kit.Tiles[Number].bIsBlank)
				{
					++Counts[FromAfar[Number]];
				}
			}
		}
		const auto MostSeen = std::ranges::max_element(Counts);
		std::vector<uint8> Pixels(static_cast<std::size_t>(MapWidth) * MapHeight);
		for (int32 Y = 0; Y < Layer.Height / Every; ++Y)
		{
			const FColour& Above = Kit.Sky[static_cast<std::size_t>(Y * Every * static_cast<int32>(Kit.Sky.size()) / Layer.Height)];
			const uint8 Sky = *MostSeen > 0 ? static_cast<uint8>(MostSeen - Counts.begin()) : NearestColour(Kit.Colours, Above);
			for (int32 X = 0; X < Layer.Width / Every; ++X)
			{
				const auto Number = static_cast<std::size_t>(Kit.NumberOf(Layer.At({X * Every, Y * Every})));
				const bool bIsSeen = Number < Kit.Tiles.size() && !Kit.Tiles[Number].bIsBlank && Kit.Tiles[Number].Picture.IsThere();
				Pixels[static_cast<std::size_t>(Y * MapWidth + X)] = bIsSeen ? FromAfar[Number] : Sky;
			}
		}
		Sheet.Replace(MapImage, Pixels);
	}
}
