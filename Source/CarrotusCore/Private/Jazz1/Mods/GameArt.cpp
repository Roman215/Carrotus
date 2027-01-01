#include "Jazz1/Mods/GameArt.h"

#include "Jazz1/Picture/Shades.h"
#include "Mods/PictureNames.h"
#include "Mods/PictureSheet.h"
#include "SpriteNames.h"

#include <algorithm>
#include <memory>

namespace Carrotus::Jazz1
{
	namespace
	{
		/** From here on colours turn, are the sky's or lie under water, in levels as in bonus stages. */
		constexpr std::size_t FirstUnsteady = 0x70;
		constexpr std::size_t AllColours = 256;

		struct FInColours
		{
			FColourSet Now;
			FColourSet Own;
			std::size_t Steady = AllColours;
		};

		FInColours Shown(const FColourSet& Shades, const FColourSet& Own, std::size_t Steady = AllColours) { return {InFullShades(Shades), InFullShades(Own), Steady}; }

		Mods::FGamePicture Coloured(Mods::FGamePicture Picture, const FInColours& Colours)
		{
			Picture.Colours = Colours.Now;
			Picture.OwnColours = Colours.Own;
			Picture.Steady = Mods::NumbersBelow(Colours.Steady);
			return Picture;
		}

		/** What a sprite lost at its edges when it was cut to size stands on its picture again, so that those of one movement lie as they are shown. */
		struct FEdge
		{
			int32 X = 0;
			int32 Y = 0;
		};

		/** The part in the sprite's own box for all who know no other, and the whole where it reaches out of it. */
		void PutSprite(FSprite& Sprite, const FEdge& Edge, const Mods::FGamePicture& Changed)
		{
			const int32 BoxWidth = Sprite.Columns * PixelsPerColumn;
			const int32 BoxHeight = Sprite.Rows;
			const int32 Left = Changed.Width / 2 - (Edge.X + BoxWidth) / 2 + Edge.X;
			const int32 Top = Changed.Height / 2 - (Edge.Y + BoxHeight) / 2 + Edge.Y;
			std::ranges::fill(Sprite.Pixels, FSprite::Clear);
			int32 FirstX = 0;
			int32 FirstY = 0;
			int32 EndX = BoxWidth;
			int32 EndY = BoxHeight;
			const auto PixelAt = [&Changed](int32 X, int32 Y) { return Changed.Pixels[static_cast<std::size_t>(Y * Changed.Width + X)]; };
			for (int32 Y = 0; Y < Changed.Height; ++Y)
			{
				for (int32 X = 0; X < Changed.Width; ++X)
				{
					const int16 Pixel = PixelAt(X, Y);
					if (Pixel == Mods::FGamePicture::Clear)
					{
						continue;
					}
					const int32 InBoxX = X - Left;
					const int32 InBoxY = Y - Top;
					if (InBoxX >= 0 && InBoxX < BoxWidth && InBoxY >= 0 && InBoxY < BoxHeight)
					{
						Sprite.Pixels[static_cast<std::size_t>(InBoxY * BoxWidth + InBoxX)] = Pixel;
					}
					FirstX = std::min(FirstX, InBoxX);
					FirstY = std::min(FirstY, InBoxY);
					EndX = std::max(EndX, InBoxX + 1);
					EndY = std::max(EndY, InBoxY + 1);
				}
			}
			if (FirstX == 0 && FirstY == 0 && EndX == BoxWidth && EndY == BoxHeight)
			{
				return;
			}
			const auto Large = std::make_shared<FLargerPicture>();
			Large->Box = {FirstX, FirstY, EndX - FirstX, EndY - FirstY};
			for (int32 Y = FirstY; Y < EndY; ++Y)
			{
				for (int32 X = FirstX; X < EndX; ++X)
				{
					const bool bOnPicture = X + Left >= 0 && X + Left < Changed.Width && Y + Top >= 0 && Y + Top < Changed.Height;
					Large->Pixels.push_back(bOnPicture ? PixelAt(X + Left, Y + Top) : FSprite::Clear);
				}
			}
			Sprite.Larger = Large;
		}

		Mods::FGamePicture PictureOf(std::string Name, FSprite& Sprite, const FEdge& Edge)
		{
			Mods::FGamePicture Picture;
			const int32 BoxWidth = Sprite.Columns * PixelsPerColumn;
			Picture.Name = std::move(Name);
			Picture.Width = Edge.X + BoxWidth;
			Picture.Height = Edge.Y + Sprite.Rows;
			Picture.Growth = Mods::EGrowth::AboutMiddle;
			Picture.Pixels.assign(static_cast<std::size_t>(Picture.Width) * static_cast<std::size_t>(Picture.Height), Mods::FGamePicture::Clear);
			for (int32 Row = 0; Row < Sprite.Rows; ++Row)
			{
				std::copy_n(Sprite.Pixels.begin() + Row * BoxWidth, BoxWidth, Picture.Pixels.begin() + (Edge.Y + Row) * Picture.Width + Edge.X);
			}
			Picture.Put = [&Sprite, Edge](const Mods::FGamePicture& Changed) { PutSprite(Sprite, Edge, Changed); };
			return Picture;
		}

		/** The font's letters in cells as large as the largest of them. */
		struct FLetterCells
		{
			static constexpr int32 Across = 16;

			int32 Width = 1;
			int32 Height = 1;

			explicit FLetterCells(const FFont& Font)
			{
				for (const FPackedPicture& Letter : Font.Letters)
				{
					Width = std::max(Width, Letter.Width);
					Height = std::max(Height, Letter.Height);
				}
			}
		};

		Mods::FGamePicture LettersOf(const FFont& Font, const FLetterCells& Cells)
		{
			Mods::FGamePicture Sheet;
			Sheet.Across = FLetterCells::Across;
			Sheet.Down = static_cast<int32>(FFont::LetterCount) / FLetterCells::Across;
			Sheet.Width = Sheet.Across * Cells.Width;
			Sheet.Height = Sheet.Down * Cells.Height;
			Sheet.Growth = Mods::EGrowth::FromCorner;
			Sheet.Pixels.assign(static_cast<std::size_t>(Sheet.Width) * static_cast<std::size_t>(Sheet.Height), Mods::FGamePicture::Clear);
			for (std::size_t Number = 0; Number < FFont::LetterCount; ++Number)
			{
				const FPackedPicture& Letter = Font.Letters[Number];
				const int32 Left = static_cast<int32>(Number) % Sheet.Across * Cells.Width;
				const int32 Top = static_cast<int32>(Number) / Sheet.Across * Cells.Height;
				for (std::size_t Place = 0; Place < Letter.Pixels.size(); ++Place)
				{
					const int32 X = Left + static_cast<int32>(Place) % Letter.Width;
					const int32 Y = Top + static_cast<int32>(Place) / Letter.Width;
					Sheet.Pixels[static_cast<std::size_t>(Y * Sheet.Width + X)] = Letter.Pixels[Place] == 0 ? Mods::FGamePicture::Clear : int16{Letter.Pixels[Place]};
				}
			}
			return Sheet;
		}

		/** A letter painted anew is as wide as what is painted; the next stands a pixel beside it. */
		void PutLetters(FFont& Font, const Mods::FGamePicture& Changed)
		{
			const std::optional<Mods::FGamePicture> Before = Mods::InSize(LettersOf(Font, FLetterCells(Font)), Changed.Width, Changed.Height);
			for (std::size_t Number = 0; Before && Number < FFont::LetterCount; ++Number)
			{
				const int32 Left = static_cast<int32>(Number) % Changed.Across * Changed.CellWidth();
				const int32 Top = static_cast<int32>(Number) / Changed.Across * Changed.CellHeight();
				int32 Width = 0;
				int32 Height = 0;
				bool bSame = true;
				const auto PlaceOf = [&](int32 X, int32 Y) { return static_cast<std::size_t>((Top + Y) * Changed.Width + Left + X); };
				for (int32 Y = 0; Y < Changed.CellHeight(); ++Y)
				{
					for (int32 X = 0; X < Changed.CellWidth(); ++X)
					{
						const int16 Pixel = Changed.Pixels[PlaceOf(X, Y)];
						bSame = bSame && Pixel == Before->Pixels[PlaceOf(X, Y)];
						Width = Pixel != Mods::FGamePicture::Clear ? std::max(Width, X + 1) : Width;
						Height = Pixel != Mods::FGamePicture::Clear ? Y + 1 : Height;
					}
				}
				if (bSame)
				{
					continue;
				}
				FPackedPicture& Letter = Font.Letters[Number];
				Letter = {Width, Height, {}};
				for (int32 Place = 0; Place < Width * Height; ++Place)
				{
					const int16 Pixel = Changed.Pixels[PlaceOf(Place % Width, Place / Width)];
					Letter.Pixels.push_back(Pixel == Mods::FGamePicture::Clear ? uint8{0} : static_cast<uint8>(Pixel));
				}
			}
		}

		/** Letters are painted in shades of whatever colour a text has: from dark to light on their file. */
		FInColours LetterShades()
		{
			constexpr std::size_t ShadeCount = 16;
			FInColours Shades{{}, {}, ShadeCount};
			for (std::size_t Number = 0; Number < Shades.Own.size(); ++Number)
			{
				const auto Shade = static_cast<uint8>(Number % ShadeCount * 0x11);
				Shades.Own[Number] = {Shade, Shade, Shade};
			}
			Shades.Now = Shades.Own;
			return Shades;
		}

		/** The colours of the first page that shows a picture. */
		const FColourSet& ColoursOfPicture(const FScene& Scene, std::size_t Picture)
		{
			static constexpr FColourSet None{};
			for (const FScenePage& Page : Scene.Pages)
			{
				for (const FSceneOrder& Order : Page.Orders)
				{
					if (const auto* const Draw = std::get_if<SceneOrder::FDrawPicture>(&Order); Draw != nullptr && Draw->Picture == Picture)
					{
						return Page.Colours;
					}
				}
			}
			return Scene.Pages.empty() ? None : Scene.Pages[0].Colours;
		}
	}

	std::string WorldNumber(int32 World) { return std::format("{:03}", World); }

	FPictureList PicturesOf(FBlocks& Blocks, std::string_view Ending, const FColourSet& Own)
	{
		constexpr int32 BlocksAcross = 10;
		const Mods::FSheetShape Shape{FBlocks::Size, FBlocks::Size, FBlocks::Count, BlocksAcross};
		return {Coloured(Mods::SheetOf("blocks/" + std::string(Ending), Shape, Blocks.Pixels, FBlocks::SkyPixel), Shown(Blocks.Colours, Own, FirstUnsteady))};
	}

	FPictureList PicturesOfWorld(FSpriteSet& Set, int32 World, const FColourSet& Colours, const FColourSet& Own)
	{
		const FInColours InColours = Shown(Colours, Own, FirstUnsteady);
		FPictureList Pictures;
		for (std::size_t Number = 0; Number < FirstLetter; ++Number)
		{
			if (FSprite& Sprite = Set.Sprites[Number]; IsOfWorld(Number) && !Sprite.Pixels.empty())
			{
				const FEdge Edge{Set.EdgeColumns[Number] * PixelsPerColumn, Set.EdgeRows[Number]};
				Pictures.push_back(Coloured(PictureOf(Mods::NumberedName("sprites/" + WorldNumber(World), Number), Sprite, Edge), InColours));
			}
		}
		return Pictures;
	}

	FPictureList PicturesOfAll(FSpriteSet& Set, const FColourSet& Colours, const FColourSet& Own)
	{
		const FInColours InColours = Shown(Colours, Own, FirstUnsteady);
		FPictureList Pictures;
		for (std::size_t Number = 0; Number < Set.Sprites.size(); ++Number)
		{
			FSprite& Sprite = Set.Sprites[Number];
			if (!IsOfWorld(Number) && !Sprite.Pixels.empty())
			{
				const bool bLetter = Number >= FirstLetter;
				const std::string Name = bLetter ? Mods::NumberedName("sprites/letters", Number - FirstLetter) : NameOfShared(Number);
				Pictures.push_back(Coloured(PictureOf(Name, Sprite, {}), InColours));
			}
		}
		return Pictures;
	}

	FPictureList PicturesOf(FPanelPictures& Panel, const FColourSet& Colours, const FColourSet& Own)
	{
		const FInColours InColours = Shown(Colours, Own, FirstUnsteady);
		const Mods::FSheetShape Weapons{FPanelPictures::WeaponWidth, FPanelPictures::WeaponHeight, FPanelPictures::WeaponCount, 2};
		return {Coloured(Mods::SheetOf("panel/panel", {FPanelPictures::Width, FPanelPictures::Height}, Panel.Panel), InColours),
			Coloured(Mods::SheetOf("panel/weapons", Weapons, Panel.Weapons), InColours)};
	}

	FPictureList PicturesOf(FMenuPictures& Menu, const FMenuPictures& Own)
	{
		constexpr uint8 Background = 0;
		constexpr Mods::FSheetShape Page{FMenuPictures::PageWidth, FMenuPictures::PageHeight};
		FPictureList Pictures;
		const auto AddMain = [&](std::string_view Name, FMainMenuPictures& Main, const FColourSet& Colours) {
			const FInColours InColours = Shown(Main.Colours, Colours);
			Pictures.push_back(Coloured(Mods::SheetOf(std::format("menu/{}-plain", Name), Page, Main.Plain, Background), InColours));
			Pictures.push_back(Coloured(Mods::SheetOf(std::format("menu/{}-lit", Name), Page, Main.Lit, Background), InColours));
		};
		AddMain("main", Menu.Usual, Own.Usual.Colours);
		AddMain("christmas", Menu.Christmas, Own.Christmas.Colours);
		Pictures.push_back(Coloured(Mods::SheetOf("menu/difficulties", Page, Menu.Difficulties.Page), Shown(Menu.Difficulties.Colours, Own.Difficulties.Colours)));
		for (std::size_t Episode = 0; Episode < Menu.Episodes.size(); ++Episode)
		{
			const Mods::FSheetShape Shape{FMenuPictures::EpisodeWidth, FMenuPictures::EpisodeHeight};
			Pictures.push_back(Coloured(Mods::SheetOf(Mods::NumberedName("menu/episodes", Episode), Shape, Menu.Episodes[Episode]), Shown(Menu.EpisodeColours, Own.EpisodeColours)));
		}
		return Pictures;
	}

	FPictureList PicturesOf(FFont& Font, std::string_view File)
	{
		Mods::FGamePicture Sheet = LettersOf(Font, FLetterCells(Font));
		Sheet.Name = "fonts/" + Mods::SmallName(File);
		Sheet.Put = [&Font](const Mods::FGamePicture& Changed) { PutLetters(Font, Changed); };
		return {Coloured(std::move(Sheet), LetterShades())};
	}

	FPictureList PicturesOf(FPlanet& Planet, int32 World, const FColourSet& Own)
	{
		return {Coloured(Mods::SheetOf("planets/" + WorldNumber(World), {FPlanet::Width, FPlanet::Height}, Planet.Pixels), Shown(Planet.Colours, Own))};
	}

	FPictureList PicturesOf(FBonusGround& Ground, std::string_view Name, const FColourSet& Own)
	{
		constexpr int32 TilesAcross = 8;
		const FInColours InColours = Shown(Ground.Colours, Own, FirstUnsteady);
		const Mods::FSheetShape Tiles{BonusTileSize, BonusTileSize, static_cast<int32>(FBonusGround::TileCount), TilesAcross};
		const std::string Folder = "bonus/" + Mods::SmallName(Name);
		return {Coloured(Mods::SheetOf(Folder + "-ground", Tiles, Ground.Tiles), InColours),
			Coloured(Mods::SheetOf(Folder + "-horizon", {FBonusGround::HorizonWidth, FBonusGround::HorizonHeight}, Ground.Horizon), InColours)};
	}

	FPictureList PicturesOf(FBonusSprites& Sprites, const FColourSet& Colours)
	{
		const FInColours InColours = Shown(Colours, Colours, FirstUnsteady);
		FPictureList Pictures;
		for (std::size_t Number = 0; Number < Sprites.Sprites.size(); ++Number)
		{
			if (FBonusSprite& Sprite = Sprites.Sprites[Number]; !Sprite.Pixels.empty())
			{
				Pictures.push_back(Coloured(Mods::SheetOf(NameOfStagePicture(Number), {Sprite.Width, Sprite.Height}, Sprite.Pixels), InColours));
			}
		}
		return Pictures;
	}

	FPictureList PicturesOf(FScene& Scene, std::string_view File, const FScene& Own)
	{
		FPictureList Pictures;
		for (std::size_t Number = 0; Number < Scene.Pictures.size(); ++Number)
		{
			if (FPackedPicture& Picture = Scene.Pictures[Number]; !Picture.IsEmpty())
			{
				Pictures.push_back(Coloured(Mods::SheetOf(Mods::NumberedName("scenes/" + Mods::SmallName(File), Number), {Picture.Width, Picture.Height}, Picture.Pixels),
					Shown(ColoursOfPicture(Scene, Number), ColoursOfPicture(Own, Number))));
			}
		}
		return Pictures;
	}

	FPaletteList PalettesOf(FBlocks& Blocks, std::string_view Ending)
	{
		const std::string Name = "blocks/" + std::string(Ending);
		return {{Name, &Blocks.Colours, true}, {Name + "/sky", &Blocks.Sky, true}, {Name + "/sky-below", &Blocks.LowSky, true}};
	}

	FPaletteList PalettesOf(FMenuPictures& Menu)
	{
		return {{"menu/main", &Menu.Usual.Colours, true}, {"menu/christmas", &Menu.Christmas.Colours, true}, {"menu/difficulties", &Menu.Difficulties.Colours, true},
			{"menu/episodes", &Menu.EpisodeColours, true}};
	}

	FPaletteList PalettesOf(FPlanet& Planet, int32 World) { return {{"planets/" + WorldNumber(World), &Planet.Colours, true}}; }

	FPaletteList PalettesOf(FBonusGround& Ground, std::string_view Name) { return {{"bonus/" + Mods::SmallName(Name), &Ground.Colours, true}}; }

	FPaletteList PalettesOf(FScene& Scene, std::string_view File)
	{
		FPaletteList Palettes;
		for (std::size_t Page = 0; Page < Scene.Pages.size(); ++Page)
		{
			Palettes.push_back({Mods::NumberedName("scenes/" + Mods::SmallName(File), Page), &Scene.Pages[Page].Colours, true});
		}
		return Palettes;
	}
}
