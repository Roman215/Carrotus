#include "Jazz1/Mods/HeroLook.h"

#include "HeardContent.h"
#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Picture/PanelPicture.h"
#include "Mods/ModFiles.h"
#include "SpriteNames.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <set>

namespace Carrotus::Jazz1
{
	namespace
	{
		constexpr std::string_view StageSprites = "bonus/sprites";
		constexpr std::string_view PanelName = "panel/panel";
		constexpr std::string_view DifficultiesName = "menu/difficulties";

		/** Who the levels show at each difficulty, on a page of the menus' own size: he waits, stands, shoots and looks up. */
		constexpr std::array<std::size_t, 4> Figures{74, 0, 9, 62};

		std::string FileOf(std::string_view Picture) { return std::string(Mods::Folder::Pictures) + "/" + std::string(Picture); }

		Mods::FColourNumbers Between(std::size_t First, std::size_t End) { return Mods::NumbersBelow(End) & ~Mods::NumbersBelow(First); }

		/** What has been painted, and in which colours. */
		struct FPainted
		{
			std::set<std::string> Names;
			Mods::FOwnColours Colours;
		};

		/** Lays the files there are over their pictures. The colours these lack get some of the free numbers. */
		FPainted Paint(const Mods::FModFiles& Files, FPictureList Pictures, const Mods::FColourNumbers& Free)
		{
			std::erase_if(Pictures, [&Files](const Mods::FGamePicture& Each) { return Files.For(FileOf(Each.Name)).empty(); });
			Mods::FColourNumbers Taken;
			for (const Mods::FGamePicture& Picture : Pictures)
			{
				Taken |= Mods::NumbersIn(Picture.Pixels);
			}
			for (Mods::FGamePicture& Picture : Pictures)
			{
				Picture.Steady = (Picture.Steady & ~Free) | Taken;
			}
			FPainted Painted;
			Painted.Colours.Collect(Files, Pictures);
			Painted.Colours.Settle(Free);
			Painted.Colours.GiveTo(Pictures);
			const std::vector<std::optional<Mods::FGamePicture>> Changed = Files.Laid(Pictures);
			for (std::size_t Index = 0; Index < Pictures.size(); ++Index)
			{
				if (Changed[Index])
				{
					Pictures[Index].Put(*Changed[Index]);
					Painted.Names.insert(Pictures[Index].Name);
				}
			}
			return Painted;
		}

		/** The figures, and those of the sprites that all worlds share for which there are files: each from the first world that has it. */
		FSpriteSet ReadShared(const FGameFolder& Folder, const Mods::FModFiles& Files)
		{
			std::set<std::size_t> Missing(Figures.begin(), Figures.end());
			for (std::size_t Number = 0; Number < FirstLetter; ++Number)
			{
				if (!IsOfWorld(Number) && !Files.For(FileOf(NameOfShared(Number))).empty())
				{
					Missing.insert(Number);
				}
			}
			FSpriteSet Shared;
			for (const std::string& World : EndingsOf(Folder, "sprites."))
			{
				if (Missing.empty())
				{
					break;
				}
				TResult<FSpriteSet> Set = IsWorld(World) ? LoadSprites(Folder, std::stoi(World)) : TResult<FSpriteSet>(FError{});
				std::erase_if(Missing, [&](std::size_t Number) {
					const bool bIsThere = Set && !Set->Sprites[Number].Pixels.empty();
					if (bIsThere)
					{
						Shared.Sprites[Number] = std::move(Set->Sprites[Number]);
					}
					return bIsThere;
				});
			}
			return Shared;
		}

		void TakeLevelPictures(const FGameFolder& Folder, const Mods::FModFiles& Files, FSpriteSet& Shared, FHeroLook& Look)
		{
			const FColourSet Colours = ColoursOfAllWorlds(Folder);
			FPictureList Pictures = PicturesOfAll(Shared, Colours, Colours);
			TResult<FPanelPictures> Panel = LoadPanelPictures(Folder);
			if (Panel)
			{
				std::ranges::move(PicturesOf(Panel.Value(), Colours, Colours), std::back_inserter(Pictures));
			}
			FPainted Painted = Paint(Files, std::move(Pictures), Between(FHeroLook::FirstColour, FHeroLook::EndOfColours));
			Look.Colours = Painted.Colours.InSixtyFour();
			Look.ColoursInFull = std::move(Painted.Colours);
			for (std::size_t Number = 0; Number < FirstLetter; ++Number)
			{
				if (Painted.Names.contains(NameOfShared(Number)))
				{
					Look.Sprites[Number] = Shared.Sprites[Number];
				}
			}
			for (int32 Row = 0; Row < FHeroLook::FaceHeight && Painted.Names.contains(std::string(PanelName)); ++Row)
			{
				const auto First = Panel->Panel.begin() + (FPanelPicture::Face.Y + Row) * FPanelPictures::Width + FPanelPicture::Face.X;
				Look.OnPanel.insert(Look.OnPanel.end(), First, First + FHeroLook::FaceWidth);
			}
		}

		/** The figure of the levels at each difficulty, twice as large: in the middle of the room beside the choices, its feet where the game's own has them. */
		void PutFigures(const FSpriteSet& Shared, const FColourSet& InLevels, FDifficultyPictures& Pictures)
		{
			constexpr std::size_t FirstOnPage = 0x50;
			constexpr int32 QuarterWidth = FMenuPictures::PageWidth / 2;
			constexpr int32 QuarterHeight = FMenuPictures::PageHeight / 2;
			constexpr int32 Middle = 83;
			constexpr int32 BelowFeet = 97;
			constexpr int32 WiderWindow = 6;
			std::ranges::fill(Pictures.Page, uint8{0});
			Pictures.Wider = WiderWindow;
			std::copy_n(InLevels.begin(), FHeroLook::EndOfColours, Pictures.Colours.begin() + FirstOnPage);
			for (std::size_t Quarter = 0; Quarter < Figures.size(); ++Quarter)
			{
				const FSprite& Figure = Shared.Sprites[Figures[Quarter]];
				const FBox Box = Figure.ShownBox();
				const std::vector<int16>& Pixels = Figure.ShownPixels();
				const auto Last = std::find_if(Pixels.rbegin(), Pixels.rend(), [](int16 Pixel) { return Pixel != FSprite::Clear; });
				const int32 Rows = Box.Width > 0 ? (static_cast<int32>(Pixels.rend() - Last) + Box.Width - 1) / Box.Width : 0;
				for (int32 Place = 0; Place < Box.Width * 2 * Rows * 2; ++Place)
				{
					const int32 InX = Place % (Box.Width * 2);
					const int32 InY = Place / (Box.Width * 2);
					const int16 Pixel = Pixels[static_cast<std::size_t>(InY / 2 * Box.Width + InX / 2)];
					const int32 X = Middle - Box.Width + InX;
					const int32 Y = BelowFeet - Rows * 2 + InY;
					if (Pixel != FSprite::Clear && X >= 0 && X < QuarterWidth && Y >= 0)
					{
						const std::size_t Row = Quarter / 2 * QuarterHeight + static_cast<std::size_t>(Y);
						Pictures.Page[Row * FMenuPictures::PageWidth + Quarter % 2 * QuarterWidth + static_cast<std::size_t>(X)] = static_cast<uint8>(FirstOnPage + static_cast<std::size_t>(Pixel));
					}
				}
			}
		}

		/** Its page, or the figures of its levels where it has only those. */
		TResult<std::optional<FDifficultyPictures>> DifficultiesOf(const FGameFolder& Folder, const Mods::FModFiles& Files, const FSpriteSet& Shared, const FHeroLook& Look)
		{
			TResult<FMenuPictures> Menu = LoadMenuPictures(Folder);
			const TResult<FMenuPictures> Own = LoadMenuPictures(Folder.WithoutMods());
			if (!Menu || !Own)
			{
				return Menu ? Own.Error() : Menu.Error();
			}
			FDifficultyPictures& Page = Menu->Difficulties;
			FPictureList Pictures = PicturesOf(Menu.Value(), Own.Value());
			std::erase_if(Pictures, [](const Mods::FGamePicture& Each) { return Each.Name != DifficultiesName; });
			constexpr std::size_t FirstOfRabbits = 16;
			constexpr std::size_t EndOfRabbits = 240;
			const FPainted Painted = Paint(Files, std::move(Pictures), Between(FirstOfRabbits, EndOfRabbits));
			if (!Painted.Names.empty())
			{
				Page.Colours = Painted.Colours.InSixtyFour().In(Page.Colours);
				return std::optional(std::move(Page));
			}
			if (std::ranges::none_of(Figures, [&Look](std::size_t Number) { return Look.Sprites.contains(Number); }))
			{
				return std::optional<FDifficultyPictures>();
			}
			PutFigures(Shared, Look.Colours.In(ColoursOfAllWorlds(Folder)), Page);
			return std::optional(std::move(Page));
		}

		void TakeStagePictures(const FGameFolder& Folder, const Mods::FModFiles& Files, FHeroLook& Look)
		{
			constexpr std::size_t ColourCount = 16;
			TResult<FBonusSprites> Stage = Files.HasUnder(FileOf(StageSprites)) ? LoadBonusSprites(Folder) : TResult<FBonusSprites>(FError{});
			if (!Stage)
			{
				return;
			}
			FPainted Painted = Paint(Files, PicturesOf(Stage.Value(), ColoursOfBonusStages(Folder)), Between(FBonusWorld::GuestColours, FBonusWorld::GuestColours + ColourCount));
			Look.ColoursInStage = Painted.Colours.InSixtyFour();
			for (std::size_t Number = 0; Number < std::min(StagePicturesOfJazz, Stage->Sprites.size()); ++Number)
			{
				if (Painted.Names.contains(NameOfStagePicture(Number)))
				{
					Look.InStage[Number] = std::move(Stage->Sprites[Number]);
				}
			}
		}
	}

	TResult<FHeroLook> ReadHeroLook(const FGameFolder& Folder, const Mods::FModFiles& Files)
	{
		const FGameFolder Own = Folder.WithoutMods();
		FHeroLook Look;
		FSpriteSet Shared = ReadShared(Own, Files);
		TakeLevelPictures(Own, Files, Shared, Look);
		TResult<std::optional<FDifficultyPictures>> Difficulties = DifficultiesOf(Folder, Files, Shared, Look);
		if (!Difficulties)
		{
			return Difficulties.Error();
		}
		Look.Difficulties = std::move(Difficulties.Value());
		TakeStagePictures(Own, Files, Look);
		Look.Sounds = ReadOwnSounds(Own, Files);
		return Look;
	}
}
