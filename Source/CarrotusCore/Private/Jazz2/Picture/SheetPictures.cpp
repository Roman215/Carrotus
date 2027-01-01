#include "Jazz2/Picture/PlayImages.h"

#include "Presentation/FrameView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <numeric>

namespace Carrotus::Jazz2
{
	namespace
	{
		/** Rows of the sheet for the pictures of a single step. */
		constexpr int32 RowsOfLevelStep = 512;

		/** A number none of a picture's pixels has, for those it leaves out; none where it draws them all. */
		class FUsedNumbers
		{
		public:
			void Add(uint8 Number) { bUsed[Number] = true; }
			uint8 Free() const
			{
				const auto Found = std::ranges::find(bUsed, false);
				return static_cast<uint8>(Found != bUsed.end() ? Found - bUsed.begin() : 0);
			}

		private:
			std::array<bool, 256> bUsed{};
		};
	}

	FPlayImages::FPlayImages(const FPlayWorld& World, IPlayPanel* Panel)
	{
		AddTiles(World);
		Sprites = PutSprites(Images, World.Bank);
		AddGround(World);
		AddRings();
		AddGlows();
		// The second game is seen from further away, and its rabbits are larger.
		constexpr int32 SizeOfArrow = 31;
		GuideArrows.emplace(Images, SizeOfArrow);
		if (Panel != nullptr)
		{
			const int32 Worn = World.Wears.front();
			Panel->PutOn(Images, Worn != 0 ? World.Looks[static_cast<std::size_t>(Worn) - 1].get() : nullptr);
		}
		Images.SetAside(RowsOfLevelStep);
	}

	FPlayImages::FPlayImages(const FAnimationBank& Bank, int32 RowsOfStep, uint8 White)
	{
		Sprites = PutSprites(Images, Bank, White);
		Images.SetAside(RowsOfStep);
	}

	void FPlayImages::AddTiles(const FPlayWorld& World)
	{
		Tiles.reserve(World.Tileset.Tiles.size());
		for (const FTile& Tile : World.Tileset.Tiles)
		{
			FUsedNumbers Used;
			bool bWhole = true;
			const auto Shows = [&Tile](std::size_t Place) { return (Tile.Shown[Place / TileSize] >> Place % TileSize & 1) != 0; };
			for (std::size_t Place = 0; Place < Tile.Pixels.size(); ++Place)
			{
				if (Shows(Place))
				{
					Used.Add(Tile.Pixels[Place]);
				}
				else
				{
					bWhole = false;
				}
			}
			if (bWhole)
			{
				Tiles.push_back({Images.Add(TileSize, TileSize, Tile.Pixels), {}});
				continue;
			}
			const uint8 Clear = Used.Free();
			std::array<uint8, TileSize * TileSize> Pixels = Tile.Pixels;
			for (std::size_t Place = 0; Place < Pixels.size(); ++Place)
			{
				if (!Shows(Place))
				{
					Pixels[Place] = Clear;
				}
			}
			Tiles.push_back({Images.Add(TileSize, TileSize, Pixels), FInk::Clearing(Clear)});
		}
	}

	std::vector<FSheetPicture> PutSprites(FImageSheet& Sheet, const FAnimationBank& Bank, uint8 White)
	{
		std::vector<FSheetPicture> Sprites(static_cast<std::size_t>(Bank.FrameCount()));
		// Pictures of a height side by side leave the least room between them.
		std::vector<int32> ByHeight(Sprites.size());
		std::iota(ByHeight.begin(), ByHeight.end(), 0);
		std::ranges::stable_sort(ByHeight, {}, [&](int32 Number) { return Bank.Drawn(Number).Height; });
		const auto NumberOf = [White](uint8 Each) { return Each == SpriteWhite ? White : Each; };
		Sheet.Expect(std::accumulate(Sprites.begin(), Sprites.end(), std::size_t{0}, [&, Number = 0](std::size_t Sum, const FSheetPicture&) mutable
		{
			const FLoadedFrame& Frame = Bank.Drawn(Number++);
			return Sum + std::size_t{Frame.Width} * Frame.Height;
		}));
		std::vector<uint8> Pixels;
		for (const int32 Number : ByHeight)
		{
			const FLoadedFrame& Frame = Bank.Drawn(Number);
			if (Number == 0 || Frame.Width == 0 || Frame.Height == 0)
			{
				continue;
			}
			const FAnimationSet& Set = Bank.SetOf(Frame);
			const FSprite& Sprite = Set.Sprites[Frame.Sprite];
			const auto EachRun = [&](auto&& Draw)
			{
				for (int32 Row = 0; Row < Frame.Height; ++Row)
				{
					Set.EachRun(Sprite, Row, [&](int32 Column, std::span<const uint8> Run) { Draw(Row * Frame.Width + Column, Run); });
				}
			};
			FUsedNumbers Used;
			EachRun([&](int32, std::span<const uint8> Run) { std::ranges::for_each(Run, [&](uint8 Each) { Used.Add(NumberOf(Each)); }); });
			const uint8 Clear = Used.Free();
			Pixels.assign(static_cast<std::size_t>(Frame.Width) * Frame.Height, Clear);
			EachRun([&](int32 Place, std::span<const uint8> Run) { std::ranges::transform(Run, Pixels.begin() + Place, NumberOf); });
			Sprites[static_cast<std::size_t>(Number)] = {Sheet.Add(Frame.Width, Frame.Height, Pixels), FInk::Clearing(Clear)};
		}
		return Sprites;
	}

	void FPlayImages::AddGround(const FPlayWorld& World)
	{
		constexpr int32 Side = FFrameGround::Side;
		constexpr int32 TilesAcross = Side / TileSize;
		constexpr uint8 UpperHalf = 0x80;
		const auto Layer = std::ranges::find_if(World.Level.Layers, [](const FLayer& Each) { return Each.bHasTiles && (Each.Flags & FLayer::Textured) != 0; });
		if (Layer == World.Level.Layers.end() || Layer->Height < TilesAcross || Layer->GroupsAcross() * 4 < TilesAcross)
		{
			return;
		}
		std::vector<uint8> Pixels(static_cast<std::size_t>(Side) * Side);
		for (int32 Y = 0; Y < Side; ++Y)
		{
			for (int32 X = 0; X < Side; ++X)
			{
				const int32 Column = X / TileSize;
				const uint16 Group = Layer->Groups[static_cast<std::size_t>(Y / TileSize * Layer->GroupsAcross() + Column / 4)];
				const uint16 Word = World.Level.Groups[Group][static_cast<std::size_t>(Column % 4)];
				const FTile& Tile = World.Tileset.Tiles[Word & TileWord::NumberMask];
				const int32 InTile = (Word & TileWord::Flipped) != 0 ? TileSize - 1 - X % TileSize : X % TileSize;
				Pixels[static_cast<std::size_t>(Y * Side + X)] = Tile.Pixels[static_cast<std::size_t>(Y % TileSize * TileSize + InTile)] | UpperHalf;
			}
		}
		GroundImage = Images.Add(Side, Side, Pixels);
	}

	const FSheetPicture& FPlayImages::Glow(float Strength) const
	{
		return Glows[static_cast<std::size_t>(std::lround(std::clamp(Strength, 0.0f, 1.0f) * static_cast<float>(GlowCount - 1)))];
	}

	void FPlayImages::AddGlows()
	{
		constexpr int32 Radius = 30;
		constexpr int32 Side = 2 * Radius + 1;
		// Many lie side by side, and what several add up to is not to be glaring.
		constexpr float Weakest = 45.0f;
		constexpr float Strongest = 130.0f;
		for (std::size_t Glow = 0; Glow < Glows.size(); ++Glow)
		{
			const float Middle = Weakest + (Strongest - Weakest) * static_cast<float>(Glow) / static_cast<float>(Glows.size() - 1);
			std::vector<uint8> Pixels;
			for (int32 Place = 0; Place < Side * Side; ++Place)
			{
				const int32 X = Place % Side - Radius;
				const int32 Y = Place / Side - Radius;
				const float Inside = std::max(1.0f - static_cast<float>(X * X + Y * Y) / static_cast<float>(Radius * Radius), 0.0f);
				Pixels.push_back(static_cast<uint8>(std::lround(Middle * Inside * Inside)));
			}
			Glows[Glow] = {Images.Add(Side, Side, Pixels), FInk::Clearing(0)};
		}
	}

	void FPlayImages::AddRings()
	{
		for (int32 Radius = 0; Radius <= WidestRing; ++Radius)
		{
			const int32 Side = 2 * Radius + 1;
			std::vector<uint8> Pixels(static_cast<std::size_t>(Side) * static_cast<std::size_t>(Side));
			const auto Lighten = [&](int32 X, int32 Y) { ++Pixels[static_cast<std::size_t>((Y + Radius) * Side + X + Radius)]; };
			int32 Out = Radius;
			int32 Off = 0;
			for (int32 Along = 0; Along <= Out; ++Along)
			{
				// All eight are drawn even where two of them are the same pixel.
				for (const int32 Way : {-Along, Along})
				{
					Lighten(Way, Out);
					Lighten(Way, -Out);
					Lighten(Out, Way);
					Lighten(-Out, Way);
				}
				Off += 2 * Along + 1;
				if (Off > Radius)
				{
					Off -= 2 * Out + 2;
					--Out;
				}
			}
			Rings.push_back({Images.Add(Side, Side, Pixels), FInk::Clearing(0)});
		}
	}

	FSheetPicture FPlayImages::AddOfStep(int32 Width, int32 Height, std::span<const uint8> Pixels, uint8 Clear)
	{
		return {Images.AddAside(Width, Height, Pixels), FInk::Clearing(Clear)};
	}
}
