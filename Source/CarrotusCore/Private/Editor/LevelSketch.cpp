#include "Editor/LevelSketch.h"

#include "Editor/FewColours.h"
#include "Editor/FirstSky.h"
#include "Episodes/LevelBuild.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Picture/Shades.h"
#include "Jazz2/Mods/GameArt.h"

#include <algorithm>
#include <format>

namespace Carrotus::Editor
{
	namespace
	{
		constexpr int32 Whole = 256;
		/** A tile's quarters, two by two. */
		constexpr int32 Quarters = 4;
		constexpr int32 HalfTile = FKitTile::Size / 2;

		struct FSum
		{
			std::array<int32, 3> Parts{};
			int32 Count = 0;

			void Add(const FColour& Colour)
			{
				std::transform(Parts.begin(), Parts.end(), Colour.begin(), Parts.begin(), std::plus<>());
				++Count;
			}
			FColour Middle() const
			{
				FColour Colour{};
				std::ranges::transform(Parts, Colour.begin(), [this](int32 Each) { return static_cast<uint8>(Each / std::max(Count, 1)); });
				return Colour;
			}
		};

		/** Calls Take with the colour of each quarter of a tile, and how much of it is there. */
		template <typename FPixelAt, typename FTake>
		void SeeFar(const FColourSet& Colours, const FPixelAt& PixelAt, const FTake& Take)
		{
			for (int32 Quarter = 0; Quarter < Quarters; ++Quarter)
			{
				FSum Sum;
				for (int32 Place = 0; Place < HalfTile * HalfTile; ++Place)
				{
					const int32 X = Quarter % 2 * HalfTile + Place % HalfTile;
					const int32 Y = Quarter / 2 * HalfTile + Place / HalfTile;
					if (const std::optional<uint8> Pixel = PixelAt(static_cast<std::size_t>(Y * FKitTile::Size + X)))
					{
						Sum.Add(Colours[*Pixel]);
					}
				}
				Take(Sum.Middle(), Sum.Count * Whole / (HalfTile * HalfTile));
			}
		}
	}

	const FLevelSketcher::FSet* FLevelSketcher::SetFor(const FGameFolder& Folder, const Episodes::FGameLevel& Model, const std::variant<FModelLevel::FFirst, FModelLevel::FSecond>& Level)
	{
		if (const auto* const Second = std::get_if<FModelLevel::FSecond>(&Level))
		{
			const auto [Kept, bIsNew] = Sets.try_emplace((*Second)->Tileset);
			FSet& Set = Kept->second;
			if (const TResult<Jazz2::FTileset> Tileset = bIsNew ? Jazz2::LoadTileset(Folder, (*Second)->Tileset) : TResult<Jazz2::FTileset>(MakeError("known")))
			{
				for (const Jazz2::FTile& Tile : Tileset->Tiles)
				{
					SeeFar(
						Tileset->Colours, [&Tile](std::size_t Place) { return (Tile.Shown[Place / FKitTile::Size] >> Place % FKitTile::Size & 1) != 0 ? std::optional(Tile.Pixels[Place]) : std::nullopt; },
						[&Set](const FColour& Colour, int32 Parts) { Set.Quarters.push_back({Colour, Parts}); });
				}
			}
			return Set.Quarters.empty() ? nullptr : &Set;
		}
		const std::optional<Episodes::FFirstPlace> Place = Episodes::FirstPlaceOf(Model.File);
		const Jazz1::FLevel& First = *std::get<FModelLevel::FFirst>(Level);
		const std::string Ending = Jazz1::BlocksOf(First, Place ? Place->World : 0);
		const auto [Kept, bIsNew] = Sets.try_emplace(std::format("{}{} {}", Ending, EditionOf(Model.Edition).Key, First.Background));
		FSet& Set = Kept->second;
		if (const TResult<Jazz1::FBlocks> Blocks = bIsNew ? Jazz1::LoadBlocks(Folder, Ending) : TResult<Jazz1::FBlocks>(MakeError("known")))
		{
			const FColourSet Colours = Jazz1::InFullShades(Blocks->Colours);
			Set.Sky = SkyOf(First, *Blocks);
			for (int32 Number = 0; Number < Jazz1::FBlocks::Count; ++Number)
			{
				const std::span<const uint8> Pixels = Blocks->Block(Number);
				SeeFar(
					Colours, [Pixels](std::size_t Pixel) { return Pixels[Pixel] != Jazz1::FBlocks::SkyPixel ? std::optional(Pixels[Pixel]) : std::nullopt; },
					[&Set](const FColour& Colour, int32 Parts) { Set.Quarters.push_back({Colour, Parts}); });
			}
		}
		return Set.Quarters.empty() ? nullptr : &Set;
	}

	std::optional<FLevelSketch> FLevelSketcher::Paint(FDesk& Desk, const IShellHost& Host, const std::string& Level)
	{
		const std::optional<Episodes::FLevelHead> Head = Desk.Episode->HeadOf(Level);
		const TResult<std::shared_ptr<const FEditionStock>> Stock = Head ? Desk.StockOf(Host, Head->Model.Edition) : TResult<std::shared_ptr<const FEditionStock>>(MakeError("no level"));
		const TResult<FModelLevel> Model = Stock ? FModelLevel::Read(Stock.Value()->Folder(), *Head) : TResult<FModelLevel>(Stock.Error());
		const FSet* const Set = Model ? SetFor(Stock.Value()->Folder(), Head->Model, Model->Beginning()) : nullptr;
		if (Set == nullptr)
		{
			return std::nullopt;
		}
		const FDrawing* const Painted = Desk.DrawingOf(Level);
		const FDrawing Drawing = Painted != nullptr ? *Painted : Model->Draw(Desk.Episode->TextOf(Level));
		const auto* const Second = std::get_if<FModelLevel::FSecond>(&Model->Beginning());
		const auto NumberOf = [Second](uint32 Tile)
		{
			auto Number = static_cast<std::size_t>(Tile & (Second == nullptr ? Jazz1::Tile::BlockMask : Jazz2::TileWord::NumberMask));
			if (Second != nullptr && Number >= static_cast<std::size_t>((*Second)->FirstAnimated))
			{
				const std::size_t Animated = Number - static_cast<std::size_t>((*Second)->FirstAnimated);
				Number = Animated < (*Second)->AnimatedTiles.size() ? (*Second)->AnimatedTiles[Animated].Frames.front() & Jazz2::TileWord::NumberMask : 0;
			}
			return Number;
		};
		const auto QuarterOf = [&](uint32 Tile, int32 Quarter)
		{
			const std::size_t Place = NumberOf(Tile) * Quarters + static_cast<std::size_t>(Second != nullptr && (Tile & Jazz2::TileWord::Flipped) != 0 ? Quarter ^ 1 : Quarter);
			return Place < Set->Quarters.size() ? Set->Quarters[Place] : FFar{};
		};
		FColourSet Sky = Set->Sky;
		if (Second != nullptr)
		{
			// Behind the second game's levels is what their farthest layer has.
			FSum Sum;
			for (const uint32 Tile : Drawing.Layers.back().Tiles)
			{
				for (int32 Quarter = 0; Quarter < Quarters; ++Quarter)
				{
					if (const FFar Far = QuarterOf(Tile, Quarter); Far.Parts > 0)
					{
						Sum.Add(Far.Colour);
					}
				}
			}
			Sky.fill(Sum.Middle());
		}

		const FTileLayer& Layer = Drawing.PlayLayer();
		FLevelSketch Sketch;
		const bool bIsWide = Layer.Width * Height >= Layer.Height * Width;
		Sketch.Width = bIsWide ? Width : std::max(Layer.Width * Height / Layer.Height, 1);
		Sketch.Height = bIsWide ? std::max(Layer.Height * Width / Layer.Width, 1) : Height;
		// Each pixel is looked at in so many places across and down.
		constexpr int32 Looks = 5;
		const auto HalfAt = [](int32 Look, int32 Halves, int32 Size) { return static_cast<int32>((int64{2} * Look + 1) * Halves / (int64{2} * Looks * Size)); };
		std::vector<FColour> Pixels;
		Pixels.reserve(static_cast<std::size_t>(Sketch.Width) * static_cast<std::size_t>(Sketch.Height));
		for (int32 Place = 0; Place < Sketch.Width * Sketch.Height; ++Place)
		{
			FSum Sum;
			for (int32 Look = 0; Look < Looks * Looks; ++Look)
			{
				const int32 X = HalfAt(Place % Sketch.Width * Looks + Look % Looks, Layer.Width * 2, Sketch.Width);
				const int32 Y = HalfAt(Place / Sketch.Width * Looks + Look / Looks, Layer.Height * 2, Sketch.Height);
				const FFar Far = QuarterOf(Layer.At({X / 2, Y / 2}), Y % 2 * 2 + X % 2);
				const FColour& Behind = Sky[static_cast<std::size_t>(Y * static_cast<int32>(Sky.size()) / (Layer.Height * 2))];
				FColour Seen{};
				std::ranges::transform(Far.Colour, Behind, Seen.begin(), [&Far](uint8 Tile, uint8 Back) { return static_cast<uint8>((Tile * Far.Parts + Back * (Whole - Far.Parts)) / Whole); });
				Sum.Add(Seen);
			}
			Pixels.push_back(Sum.Middle());
		}
		FFewColours Few = InFewColours(Pixels, FLevelSketch::MostColours);
		Sketch.Pixels = std::move(Few.Numbers);
		Sketch.Colours = std::move(Few.Colours);
		return Sketch;
	}
}
