#include "Guests/BonusGuest.h"

#include "BonusArt.h"
#include "Foundation/Inflate.h"
#include "Guests/GuestGames.h"
#include "Jazz1/Mods/GameArt.h"
#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Mods/OwnColours.h"
#include "Presentation/FewerColours.h"

#include <algorithm>
#include <optional>

namespace Carrotus
{
	namespace
	{
		using Guests::FBonusArt;

		/** Jazz's pictures come first; three of their numbers have none. */
		constexpr int32 PictureCount = 0x2e;

		constexpr int32 SheetWidth = FBonusArt::CellWidth * FBonusArt::CellsAcross;
		constexpr std::size_t FirstColour = Jazz1::FBonusWorld::GuestColours;
		constexpr std::size_t ColourCount = 16;

		/** Somebody's cells, and their colours in 256 shades. */
		struct FBonusSheet
		{
			std::vector<uint8> Pixels;
			std::vector<FColour> Colours;
		};

		std::optional<FBonusSheet> SheetOf(Jazz1::EHero Hero)
		{
			if (Hero != Jazz1::EHero::Spaz && Hero != Jazz1::EHero::Lori)
			{
				return std::nullopt;
			}
			const FBonusArt& Art = Hero == Jazz1::EHero::Spaz ? Guests::BonusSpaz : Guests::BonusLori;
			TResult<std::vector<uint8>> Pixels = Inflate(Art.Pixels, FBonusArt::PixelCount);
			if (!Pixels)
			{
				return std::nullopt;
			}
			FBonusSheet Sheet{std::move(Pixels.Value()), std::vector<FColour>(Art.Colours.size() / 3)};
			for (std::size_t Index = 0; Index < Art.Colours.size(); ++Index)
			{
				Sheet.Colours[Index / 3][Index % 3] = Art.Colours[Index];
			}
			return Sheet;
		}

		/** The rows of a cell within a sheet, and where each begins. */
		constexpr std::size_t PlaceInSheet(std::size_t Cell, int32 Row)
		{
			constexpr std::size_t Across = FBonusArt::CellsAcross;
			return (Cell / Across * FBonusArt::CellHeight + static_cast<std::size_t>(Row)) * SheetWidth + Cell % Across * FBonusArt::CellWidth;
		}

		Mods::FGamePicture EmptySheet()
		{
			Mods::FGamePicture Sheet;
			Sheet.Name = "bonus";
			Sheet.Width = SheetWidth;
			Sheet.Height = FBonusArt::CellHeight * FBonusArt::CellsDown;
			Sheet.Across = FBonusArt::CellsAcross;
			Sheet.Down = FBonusArt::CellsDown;
			Sheet.Pixels.assign(FBonusArt::PixelCount, Mods::FGamePicture::Clear);
			return Sheet;
		}

		/** Jazz's own pictures, each in its cell's left upper corner, where the stage has it too. */
		std::optional<Mods::FGamePicture> SheetOfJazz(const FGameFolder& FirstGame)
		{
			const FGameFolder Folder = FirstGame.WithoutMods();
			TResult<Jazz1::FBonusSprites> Sprites = Jazz1::LoadBonusSprites(Folder);
			if (!Sprites)
			{
				return std::nullopt;
			}
			Mods::FGamePicture Sheet = EmptySheet();
			const Jazz1::FPictureList Own = Jazz1::PicturesOf(Sprites.Value(), Jazz1::ColoursOfBonusStages(Folder));
			if (!Own.empty())
			{
				Sheet.Colours = Own.front().Colours;
				Sheet.OwnColours = Own.front().OwnColours;
				Sheet.Steady = Own.front().Steady;
			}
			for (std::size_t Number = 0; Number < std::min<std::size_t>(PictureCount, Sprites->Sprites.size()); ++Number)
			{
				const Jazz1::FBonusSprite& Sprite = Sprites->Sprites[Number];
				const int32 Rows = Sprite.Pixels.empty() ? 0 : std::min(Sprite.Height, FBonusArt::CellHeight);
				for (int32 Row = 0; Row < Rows; ++Row)
				{
					std::copy_n(Sprite.Pixels.begin() + Row * Sprite.Width, std::min(Sprite.Width, FBonusArt::CellWidth), Sheet.Pixels.begin() + static_cast<std::ptrdiff_t>(PlaceInSheet(Number, Row)));
				}
			}
			return Sheet;
		}

		/** Takes the cells away that a character's sheet shows as Jazz has them: the stage has him in colours of its own. */
		void LeaveToJazz(const Mods::FGamePicture& His, Mods::FGamePicture& Sheet)
		{
			for (std::size_t Cell = 0; Cell < std::size_t{FBonusArt::CellsAcross} * FBonusArt::CellsDown; ++Cell)
			{
				const auto EachRow = [&](auto Do) {
					for (int32 Row = 0; Row < FBonusArt::CellHeight; ++Row)
					{
						Do(static_cast<std::ptrdiff_t>(PlaceInSheet(Cell, Row)));
					}
				};
				bool bSame = true;
				EachRow([&](std::ptrdiff_t First) { bSame = bSame && std::equal(Sheet.Pixels.begin() + First, Sheet.Pixels.begin() + First + FBonusArt::CellWidth, His.Pixels.begin() + First); });
				if (bSame)
				{
					EachRow([&](std::ptrdiff_t First) { std::fill_n(Sheet.Pixels.begin() + First, FBonusArt::CellWidth, Mods::FGamePicture::Clear); });
				}
			}
		}

		/** What the character's files make of the rabbit's cells, in as few colours as the stage has room for; nothing where they leave them as they are. */
		std::optional<FBonusSheet> SheetOf(const Mods::FCharacter& Own, const FGameFolder& FirstGame)
		{
			if (Own.Files == nullptr || Own.Files->For("pictures/bonus").empty())
			{
				return std::nullopt;
			}
			const Mods::FGamePicture Before = BonusSheetOf(Own.Base, &FirstGame).value_or(EmptySheet());
			Mods::FGamePicture Shown = Before;
			Shown.Steady |= Mods::NumbersIn(Shown.Pixels);
			Mods::FOwnColours Colours;
			Colours.Collect(*Own.Files, {&Shown, 1});
			Colours.Settle(~Mods::FColourNumbers());
			Colours.GiveTo({&Shown, 1});
			std::optional<Mods::FGamePicture> Changed = Own.Files->Laid(Shown);
			if (!Changed)
			{
				return std::nullopt;
			}
			if (Own.Base != Mods::EPlaysLike::Spaz && Own.Base != Mods::EPlaysLike::Lori)
			{
				LeaveToJazz(Before, *Changed);
			}
			std::vector<FColour> Painted;
			for (const int16 Number : Changed->Pixels)
			{
				if (Number != Mods::FGamePicture::Clear)
				{
					Painted.push_back(Changed->Colours[static_cast<std::size_t>(Number)]);
				}
			}
			FFewerColours Few = WithFewerColours(Painted, ColourCount);
			FBonusSheet Sheet{std::vector<uint8>(FBonusArt::PixelCount), std::move(Few.Colours)};
			for (std::size_t Place = 0, Next = 0; Place < Sheet.Pixels.size(); ++Place)
			{
				if (Changed->Pixels[Place] != Mods::FGamePicture::Clear)
				{
					Sheet.Pixels[Place] = static_cast<uint8>(FirstColour + Few.Numbers[Next++]);
				}
			}
			return Sheet;
		}

		/** A cell's pixels, or none where nothing is painted in it. */
		std::vector<int16> ReadCell(std::span<const uint8> Sheet, std::size_t Number)
		{
			std::vector<int16> Pixels;
			Pixels.reserve(std::size_t{FBonusArt::CellWidth} * FBonusArt::CellHeight);
			for (int32 Row = 0; Row < FBonusArt::CellHeight; ++Row)
			{
				for (const uint8 Pixel : Sheet.subspan(PlaceInSheet(Number, Row), FBonusArt::CellWidth))
				{
					Pixels.push_back(Pixel != 0 ? Pixel : int16{-1});
				}
			}
			const bool bIsEmpty = std::ranges::all_of(Pixels, [](int16 Pixel) { return Pixel < 0; });
			return bIsEmpty ? std::vector<int16>{} : Pixels;
		}

		void Show(const FBonusSheet& Sheet, Jazz1::FBonusWorld& World)
		{
			for (std::size_t Number = 0; Number < static_cast<std::size_t>(std::min(PictureCount, World.Sprites.FirstLetter)); ++Number)
			{
				if (std::vector<int16> Pixels = ReadCell(Sheet.Pixels, Number); !Pixels.empty())
				{
					World.Sprites.Sprites[Number] = {FBonusArt::CellWidth, FBonusArt::CellHeight, false, FBonusArt::CellWidth, std::move(Pixels)};
				}
			}
			std::ranges::transform(Sheet.Colours, World.Ground.Colours.begin() + FirstColour,
				[](FColour Colour)
				{
					constexpr uint8 ShadesInOne = 4;
					std::ranges::for_each(Colour, [](uint8& Part) { Part /= ShadesInOne; });
					return Colour;
				});
			World.bHasGuest = true;
		}
	}

	std::optional<Mods::FGamePicture> BonusSheetOf(Mods::EPlaysLike Base, const FGameFolder* FirstGame)
	{
		const bool bDrawnForPort = Base == Mods::EPlaysLike::Spaz || Base == Mods::EPlaysLike::Lori;
		if (!bDrawnForPort)
		{
			return FirstGame != nullptr ? SheetOfJazz(*FirstGame) : std::nullopt;
		}
		const std::optional<FBonusSheet> Drawn = SheetOf(Base == Mods::EPlaysLike::Spaz ? Jazz1::EHero::Spaz : Jazz1::EHero::Lori);
		if (!Drawn)
		{
			return std::nullopt;
		}
		Mods::FGamePicture Sheet = EmptySheet();
		std::ranges::transform(Drawn->Pixels, Sheet.Pixels.begin(), [](uint8 Number) { return Number != 0 ? int16{Number} : Mods::FGamePicture::Clear; });
		std::ranges::copy(Drawn->Colours, Sheet.Colours.begin() + FirstColour);
		Sheet.OwnColours = Sheet.Colours;
		Sheet.Steady = Mods::NumbersIn(Sheet.Pixels);
		return Sheet;
	}

	void ShowInBonusStage(Jazz1::EHero Hero, Jazz1::FBonusWorld& World)
	{
		if (const std::optional<FBonusSheet> Sheet = SheetOf(Hero))
		{
			Show(*Sheet, World);
		}
	}

	void ShowInBonusStage(const Mods::FCharacter& Own, const FGameFolder& Folder, Jazz1::FBonusWorld& World)
	{
		if (const std::optional<FBonusSheet> Sheet = SheetOf(Own, Folder))
		{
			Show(*Sheet, World);
			return;
		}
		ShowInBonusStage(Guests::HeroOf(Own), World);
	}

	void ShowInBonusStage(const Jazz1::FHeroLook& Look, Jazz1::FBonusWorld& World)
	{
		for (const auto& [Number, Sprite] : Look.InStage)
		{
			World.Sprites.Sprites[Number] = Sprite;
		}
		World.Ground.Colours = Look.ColoursInStage.In(World.Ground.Colours);
		World.bHasGuest = Look.ColoursInStage.AtNumbers().any();
	}
}
