#include "Jazz2/Mods/GameArt.h"

#include "Jazz2/Play/PlayWorld.h"
#include "Mods/PictureNames.h"
#include "Mods/PictureSheet.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		using Mods::FGamePicture;

		/** The part of a sheet that one picture of an animation has. */
		struct FCell
		{
			int32 Width = 1;
			int32 Height = 1;
			/** Where in it an object's place is. */
			int32 PlaceX = 0;
			int32 PlaceY = 0;
			Mods::EGrowth Growth = Mods::EGrowth::AboutMiddle;

			/** The same for the pictures of a changed sheet. */
			FCell On(const FGamePicture& Sheet) const
			{
				const bool bAboutMiddle = Growth == Mods::EGrowth::AboutMiddle;
				return {Sheet.CellWidth(), Sheet.CellHeight(), bAboutMiddle ? Sheet.CellWidth() / 2 : PlaceX, bAboutMiddle ? Sheet.CellHeight() / 2 : PlaceY, Growth};
			}
		};

		bool IsEmpty(const FSprite& Sprite) { return Sprite.Width == 0 || Sprite.Height == 0; }

		/** Its place is the cell's middle, unless that would leave most of the cell empty: letters hang from theirs. */
		FCell CellFor(std::span<const FSprite> Sprites)
		{
			constexpr int32 MostEmpty = 3;
			int32 Left = 0;
			int32 Top = 0;
			int32 Right = 1;
			int32 Bottom = 1;
			bool bFirst = true;
			for (const FSprite& Sprite : Sprites)
			{
				if (IsEmpty(Sprite))
				{
					continue;
				}
				Left = bFirst ? Sprite.Hot.X : std::min<int32>(Left, Sprite.Hot.X);
				Top = bFirst ? Sprite.Hot.Y : std::min<int32>(Top, Sprite.Hot.Y);
				Right = bFirst ? Sprite.Hot.X + Sprite.Width : std::max(Right, Sprite.Hot.X + Sprite.Width);
				Bottom = bFirst ? Sprite.Hot.Y + Sprite.Height : std::max(Bottom, Sprite.Hot.Y + Sprite.Height);
				bFirst = false;
			}
			const int32 Width = Right - Left;
			const int32 Height = Bottom - Top;
			const int32 HalfWidth = std::max(-Left, Right);
			const int32 HalfHeight = std::max(-Top, Bottom);
			if (4 * HalfWidth * HalfHeight > MostEmpty * Width * Height)
			{
				return {Width, Height, -Left, -Top, Mods::EGrowth::FromCorner};
			}
			return {2 * HalfWidth, 2 * HalfHeight, HalfWidth, HalfHeight, Mods::EGrowth::AboutMiddle};
		}

		/** A sprite as it lies in a cell, what reaches out of it cut off. */
		std::vector<int16> Unpacked(const FAnimationSet& Set, const FSprite& Sprite, const FCell& Cell)
		{
			std::vector<int16> Pixels(static_cast<std::size_t>(Cell.Width) * static_cast<std::size_t>(Cell.Height), FGamePicture::Clear);
			const int32 Left = Cell.PlaceX + Sprite.Hot.X;
			const int32 Top = Cell.PlaceY + Sprite.Hot.Y;
			for (int32 Row = std::max(0, -Top); Row < std::min<int32>(Sprite.Height, Cell.Height - Top); ++Row)
			{
				Set.EachRun(Sprite, Row, [&](int32 Column, std::span<const uint8> Run) {
					for (std::size_t Index = 0; Index < Run.size(); ++Index)
					{
						const int32 X = Left + Column + static_cast<int32>(Index);
						if (X >= 0 && X < Cell.Width)
						{
							Pixels[static_cast<std::size_t>((Top + Row) * Cell.Width + X)] = Run[Index];
						}
					}
				});
			}
			return Pixels;
		}

		void PackRow(std::span<const int16> Row, std::vector<uint8>& Codes)
		{
			constexpr std::size_t Longest = SpriteCode::CountMask;
			while (!Row.empty())
			{
				const bool bClear = Row.front() == FGamePicture::Clear;
				const auto End = std::ranges::find_if(Row, [bClear](int16 Pixel) { return (Pixel == FGamePicture::Clear) != bClear; });
				const std::size_t Count = std::min(static_cast<std::size_t>(End - Row.begin()), Longest);
				Codes.push_back(static_cast<uint8>(Count | (bClear ? 0 : SpriteCode::EndOfRow)));
				if (!bClear)
				{
					std::ranges::transform(Row.first(Count), std::back_inserter(Codes), [](int16 Pixel) { return static_cast<uint8>(Pixel); });
				}
				Row = Row.subspan(Count);
			}
			Codes.push_back(SpriteCode::EndOfRow);
		}

		/** Gives a sprite what a cell shows, cut to what is painted. */
		void Pack(FAnimationSet& Set, FSprite& Sprite, const std::vector<int16>& Pixels, const FCell& Cell)
		{
			int32 Left = Cell.Width;
			int32 Top = Cell.Height;
			int32 Right = 0;
			int32 Bottom = 0;
			for (int32 Place = 0; Place < static_cast<int32>(Pixels.size()); ++Place)
			{
				if (Pixels[static_cast<std::size_t>(Place)] != FGamePicture::Clear)
				{
					const int32 X = Place % Cell.Width;
					const int32 Y = Place / Cell.Width;
					Left = std::min(Left, X);
					Right = std::max(Right, X + 1);
					Top = std::min(Top, Y);
					Bottom = Y + 1;
				}
			}
			if (Right == 0)
			{
				// One that is all clear is a clear pixel: what measures a picture needs a size.
				Left = Cell.PlaceX;
				Top = Cell.PlaceY;
				Sprite.Width = Sprite.Height = 1;
			}
			else
			{
				Sprite.Width = static_cast<uint16>(Right - Left);
				Sprite.Height = static_cast<uint16>(Bottom - Top);
			}
			Sprite.Hot = {static_cast<int16>(Left - Cell.PlaceX), static_cast<int16>(Top - Cell.PlaceY)};
			Sprite.FirstRow = static_cast<uint32>(Set.Rows.size());
			for (int32 Row = 0; Row < Sprite.Height; ++Row)
			{
				Set.Rows.push_back(static_cast<uint32>(Set.Codes.size()));
				const auto First = static_cast<std::size_t>((Top + Row) * Cell.Width + Left);
				PackRow(Right == 0 ? std::span<const int16>() : std::span(Pixels).subspan(First, Sprite.Width), Set.Codes);
			}
		}

		/** Do(row on the sheet, row in the cell) for each row of the cell of a number. */
		template <typename TDo>
		void EachRow(const FGamePicture& Sheet, const FCell& Cell, std::size_t Number, TDo Do)
		{
			const auto Width = static_cast<std::size_t>(Cell.Width);
			const auto Across = static_cast<std::size_t>(Sheet.Across);
			const std::size_t First = Number / Across * static_cast<std::size_t>(Cell.Height * Sheet.Width) + Number % Across * Width;
			for (std::size_t Row = 0; Row < static_cast<std::size_t>(Cell.Height); ++Row)
			{
				Do(First + Row * static_cast<std::size_t>(Sheet.Width), Row * Width);
			}
		}

		FGamePicture SheetOf(const FAnimationSet& Set, std::span<const FSprite> Sprites, const FCell& Cell)
		{
			constexpr int32 MostAcross = 16;
			const auto Count = static_cast<int32>(Sprites.size());
			FGamePicture Sheet;
			Sheet.Across = std::min(Count, MostAcross);
			Sheet.Down = (Count + Sheet.Across - 1) / Sheet.Across;
			Sheet.Width = Sheet.Across * Cell.Width;
			Sheet.Height = Sheet.Down * Cell.Height;
			Sheet.Growth = Cell.Growth;
			Sheet.Pixels.assign(static_cast<std::size_t>(Sheet.Width) * static_cast<std::size_t>(Sheet.Height), FGamePicture::Clear);
			for (std::size_t Number = 0; Number < Sprites.size(); ++Number)
			{
				const std::vector<int16> Pixels = Unpacked(Set, Sprites[Number], Cell);
				EachRow(Sheet, Cell, Number, [&](std::size_t OnSheet, std::size_t InCell) {
					std::copy_n(Pixels.begin() + static_cast<std::ptrdiff_t>(InCell), Cell.Width, Sheet.Pixels.begin() + static_cast<std::ptrdiff_t>(OnSheet));
				});
			}
			return Sheet;
		}

		/** Only those that show something else are packed anew. */
		void PutSprites(FAnimationSet& Set, const FAnimation& Animation, const FCell& Before, const FGamePicture& Changed)
		{
			const FCell Cell = Before.On(Changed);
			std::vector<int16> Pixels(static_cast<std::size_t>(Cell.Width) * static_cast<std::size_t>(Cell.Height));
			for (std::size_t Number = 0; Number < Animation.Count; ++Number)
			{
				EachRow(Changed, Cell, Number, [&](std::size_t OnSheet, std::size_t InCell) {
					std::copy_n(Changed.Pixels.begin() + static_cast<std::ptrdiff_t>(OnSheet), Cell.Width, Pixels.begin() + static_cast<std::ptrdiff_t>(InCell));
				});
				FSprite& Sprite = Set.Sprites[Animation.First + Number];
				if (Pixels != Unpacked(Set, Sprite, Cell))
				{
					Pack(Set, Sprite, Pixels, Cell);
				}
			}
		}

		FGamePicture OfEpisode(std::string Name, FEpisodePicture& Shown, const FSetColours& Menus)
		{
			FGamePicture Picture = Mods::SheetOf(std::move(Name), {Shown.Width, Shown.Height}, Shown.Pixels, uint8{0});
			Picture.Colours = Menus.Now;
			Picture.OwnColours = Menus.Own;
			Picture.Steady = Menus.Steady;
			return Picture;
		}
	}

	FPictureList PicturesOf(FAnimationSet& Set, int32 Number, const FSetColours& Colours, std::span<const int32> Only)
	{
		FPictureList Pictures;
		for (std::size_t Index = 0; Index < Set.Animations.size(); ++Index)
		{
			const FAnimation Animation = Set.Animations[Index];
			const std::span<const FSprite> Sprites = std::span(Set.Sprites).subspan(Animation.First, Animation.Count);
			const bool bWanted = Only.empty() || std::ranges::find(Only, static_cast<int32>(Index)) != Only.end();
			if (!bWanted || std::ranges::all_of(Sprites, IsEmpty))
			{
				continue;
			}
			const FCell Cell = CellFor(Sprites);
			FGamePicture& Sheet = Pictures.emplace_back(SheetOf(Set, Sprites, Cell));
			Sheet.Name = NameOfPicture(Number, Index);
			Sheet.Colours = Colours.Now;
			Sheet.OwnColours = Colours.Own;
			// Letters are drawn in shades of whatever colour a text has.
			Sheet.Steady = Number == AnimationSet::Font || Number == AnimationSet::MenuFont ? Mods::NumbersIn(Sheet.Pixels) : Colours.Steady;
			Sheet.Put = [&Set, Animation, Cell](const FGamePicture& Changed) { PutSprites(Set, Animation, Cell, Changed); };
		}
		return Pictures;
	}

	FPictureList PicturesOf(FTileset& Tileset, std::string_view File, const FColourSet& Own)
	{
		constexpr int32 TilesAcross = 10;
		constexpr std::size_t Side = TileSize;
		// Where a tile and its pixel lie on the sheet.
		const auto PlaceOf = [](std::size_t Tile, std::size_t Pixel) {
			return (Tile / TilesAcross * Side + Pixel / Side) * TilesAcross * Side + Tile % TilesAcross * Side + Pixel % Side;
		};
		FPictureList Pictures(1);
		FGamePicture& Sheet = Pictures[0];
		Sheet.Name = "tilesets/" + Mods::SmallName(File);
		Sheet.Across = TilesAcross;
		Sheet.Down = (static_cast<int32>(Tileset.Tiles.size()) + TilesAcross - 1) / TilesAcross;
		Sheet.Width = Sheet.Across * TileSize;
		Sheet.Height = Sheet.Down * TileSize;
		Sheet.Colours = Tileset.Colours;
		Sheet.OwnColours = Own;
		Sheet.Pixels.assign(static_cast<std::size_t>(Sheet.Width) * static_cast<std::size_t>(Sheet.Height), FGamePicture::Clear);
		for (std::size_t Number = 0; Number < Tileset.Tiles.size(); ++Number)
		{
			const FTile& Tile = Tileset.Tiles[Number];
			for (std::size_t Pixel = 0; Pixel < Tile.Pixels.size(); ++Pixel)
			{
				if ((Tile.Shown[Pixel / Side] >> Pixel % Side & 1) != 0)
				{
					Sheet.Pixels[PlaceOf(Number, Pixel)] = Tile.Pixels[Pixel];
				}
			}
		}
		Sheet.Put = [&Tileset, PlaceOf](const FGamePicture& Changed) {
			for (std::size_t Number = 0; Number < Tileset.Tiles.size(); ++Number)
			{
				FTile& Tile = Tileset.Tiles[Number];
				Tile.Shown = {};
				for (std::size_t Pixel = 0; Pixel < Tile.Pixels.size(); ++Pixel)
				{
					// What does not show keeps its colour: ground that is seen from the side shows it all the same.
					if (const int16 Now = Changed.Pixels[PlaceOf(Number, Pixel)]; Now != FGamePicture::Clear)
					{
						Tile.Pixels[Pixel] = static_cast<uint8>(Now);
						Tile.Shown[Pixel / Side] |= uint32{1} << Pixel % Side;
					}
				}
			}
		};
		return Pictures;
	}

	FPictureList PicturesOf(FEpisodeFile& Episode, std::string_view File, const FSetColours& Menus)
	{
		const std::string Name = "episodes/" + Mods::SmallName(File);
		return {OfEpisode(Name + "/picture", Episode.Picture, Menus), OfEpisode(Name + "/title", Episode.Title, Menus), OfEpisode(Name + "/title-unlit", Episode.TitleUnlit, Menus)};
	}

	std::vector<Mods::FGamePalette> PalettesOf(FTileset& Tileset, std::string_view File) { return {{"tilesets/" + Mods::SmallName(File), &Tileset.Colours}}; }
}
