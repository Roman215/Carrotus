#include "Jazz1/Bonus/Bonus.h"
#include "Jazz1/Mods/GameArt.h"
#include "Jazz1/Mods/GameContent.h"
#include "Library/GameFolder.h"
#include "Mods/ModFiles.h"

#include "Support/ContentCheck.h"
#include "Support/Jazz1Game.h"
#include "Support/PlayerGames.h"
#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>
#include <map>
#include <set>

using namespace Carrotus;
using namespace Carrotus::Jazz1;

namespace
{
	std::string Text(const std::vector<uint8>& Bytes) { return {Bytes.begin(), Bytes.end()}; }

	/** The game's folder with a folder of files laid over it. */
	FGameFolder With(const Tests::FScratchFolder& Files)
	{
		return FGameFolder(Tests::PlayerGames().Find(EEdition::Jazz1)->Folder(), Mods::FModFiles::Gather(std::array{Files.Path}));
	}

	const Mods::FGamePicture& Named(const FPictureList& Pictures, std::string_view Name)
	{
		const auto Found = std::ranges::find(Pictures, Name, &Mods::FGamePicture::Name);
		REQUIRE(Found != Pictures.end());
		return *Found;
	}
}

TEST_CASE("All of the first game's pictures and colours can be put into files and back", "[Jazz1][Mods]")
{
	for (const EEdition Edition : {EEdition::Jazz1, EEdition::HolidayHare95})
	{
		const FInstalledEdition* const Found = Tests::PlayerGames().Find(Edition);
		if (Found == nullptr)
		{
			SKIP("the player's copy was not found");
		}
		const Tests::FContentCount Count = Tests::CheckContent(ContentOf(*Found));
		CHECK(Count.Pictures > (Edition == EEdition::Jazz1 ? 1300u : 150u));
		CHECK(Count.Palettes > (Edition == EEdition::Jazz1 ? 60u : 3u));
	}
}

TEST_CASE("What all worlds share has the same names and pixels in both editions, and colours in each", "[Jazz1][Mods]")
{
	CARROTUS_REQUIRE_EDITION(LongFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(ShortFolder, EEdition::HolidayHare95);
	const auto SharedOf = [](const FGameFolder& Folder, std::span<const int32> Worlds) {
		std::map<std::string, std::vector<int16>> Shared;
		const FColourSet Colours = ColoursOfAllWorlds(Folder);
		// The short edition has none of the files that the long one takes them from.
		CHECK(std::set(Colours.begin(), Colours.end()).size() > 100);
		for (const int32 World : Worlds)
		{
			TResult<FSpriteSet> Set = LoadSprites(Folder, World);
			REQUIRE(Set);
			for (Mods::FGamePicture& Picture : PicturesOfAll(Set.Value(), Colours, Colours))
			{
				if (Picture.Name.starts_with("sprites/shared/"))
				{
					Shared.emplace(Picture.Name, std::move(Picture.Pixels));
				}
			}
		}
		return Shared;
	};
	const auto Long = SharedOf(LongFolder, std::array{0, 21, 40});
	const auto Short = SharedOf(ShortFolder, std::array{50, 51});
	CHECK(Short.size() > 200);
	for (const auto& [Name, Pixels] : Short)
	{
		CAPTURE(Name);
		const auto Other = Long.find(Name);
		REQUIRE(Other != Long.end());
		CHECK(Other->second == Pixels);
	}
}

TEST_CASE("A sprite painted larger is shown so and touched as before", "[Jazz1][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const TResult<FBlocks> Blocks = LoadBlocks(Folder, "000");
	TResult<FSpriteSet> Set = LoadSprites(Folder, 0);
	REQUIRE(Blocks);
	REQUIRE(Set);
	const FSpriteSet Own = Set.Value();
	const FPictureList Pictures = PicturesOfWorld(Set.Value(), 0, Blocks->Colours, Blocks->Colours);
	const Mods::FGamePicture& First = Pictures.front();
	const auto Number = static_cast<std::size_t>(std::stoi(First.Name.substr(First.Name.rfind('/') + 1)));
	const std::string World = First.Name.substr(0, First.Name.rfind('/'));

	// A pixel in each corner of a picture eight pixels larger on every side, and one in the middle of what there was.
	Mods::FGamePicture Large = *Mods::InSize(First, First.Width + 16, First.Height + 16);
	for (const std::size_t Corner : {std::size_t{0}, static_cast<std::size_t>(Large.Width - 1), Large.Pixels.size() - 1})
	{
		Large.Pixels[Corner] = 0x21;
	}
	const Tests::FScratchFolder Files("GameArt");
	Files.Write("pictures/" + World + "-anything/" + std::to_string(Number) + "-larger.png", Text(Mods::WriteFile(Large)));
	const FGameFolder Changed = With(Files);
	const TResult<FSpriteSet> Now = LoadSprites(Changed, 0);
	REQUIRE(Now);
	const FSprite& Sprite = Now->Sprites[Number];
	CHECK(Sprite.Columns == Own.Sprites[Number].Columns);
	CHECK(Sprite.Rows == Own.Sprites[Number].Rows);
	CHECK(Sprite.Pixels == Own.Sprites[Number].Pixels);
	REQUIRE(Sprite.Larger);
	const FBox Box = Sprite.ShownBox();
	CHECK(Box == FBox{-8 - Own.EdgeColumns[Number] * PixelsPerColumn, -8 - Own.EdgeRows[Number], Large.Width, Large.Height});
	CHECK(Sprite.ShownPixels() == Large.Pixels);
	for (std::size_t Other = 0; Other < Own.Sprites.size(); ++Other)
	{
		CHECK((Other == Number || (Now->Sprites[Other].Pixels == Own.Sprites[Other].Pixels && !Now->Sprites[Other].Larger)));
	}

	// Another world has its own of that number.
	const TResult<FSpriteSet> Elsewhere = LoadSprites(Changed, 1);
	REQUIRE(Elsewhere);
	CHECK(!Elsewhere->Sprites[Number].Larger);
	CHECK(Changed.Mods()->Notes().empty());
}

TEST_CASE("Files stand in for blocks, colours, letters and whole files of the first game", "[Jazz1][Mods]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	TResult<FBlocks> Blocks = LoadBlocks(Folder, "003");
	TResult<FFont> Font = LoadFont(Folder, "FONTMN2.0FN");
	REQUIRE(Blocks);
	REQUIRE(Font);
	const FBlocks Own = Blocks.Value();
	const FFont OwnFont = Font.Value();
	const Tests::FScratchFolder Files("GameArtOthers");

	// The first pixel of the block below the first, and the sky in place of the pixel beside it.
	Mods::FGamePicture Sheet = Named(PicturesOf(Blocks.Value(), "003", Own.Colours), "blocks/003");
	const std::size_t Place = static_cast<std::size_t>(FBlocks::Size) * static_cast<std::size_t>(Sheet.Width);
	Sheet.Pixels[Place] = 0x12;
	Sheet.Pixels[Place + 1] = Mods::FGamePicture::Clear;
	Files.Write("pictures/blocks/003.png", Text(Mods::WriteFile(Sheet)));
	Blocks->Colours[5] = {1, 2, 3};
	Files.Write("palettes/blocks/003.png", Text(Mods::WriteFile(PalettesOf(Blocks.Value(), "003")[0])));

	Mods::FGamePicture Letters = PicturesOf(Font.Value(), "FONTMN2.0FN")[0];
	const std::size_t Cell = 0x21;
	const auto CellX = static_cast<int32>(Cell) % Letters.Across * Letters.CellWidth();
	const auto CellY = static_cast<int32>(Cell) / Letters.Across * Letters.CellHeight();
	for (int32 Y = 0; Y < Letters.CellHeight(); ++Y)
	{
		for (int32 X = 0; X < Letters.CellWidth(); ++X)
		{
			Letters.Pixels[static_cast<std::size_t>((CellY + Y) * Letters.Width + CellX + X)] = X < 3 && Y < 2 ? int16{7} : Mods::FGamePicture::Clear;
		}
	}
	Files.Write("pictures/fonts/fontmn2.png", Text(Mods::WriteFile(Letters)));
	Files.Write("files/level0.000", "no level");

	const FGameFolder Changed = With(Files);
	const TResult<FBlocks> Now = LoadBlocks(Changed, "003");
	REQUIRE(Now);
	constexpr std::size_t Block = 10;
	std::vector<uint8> Wanted = Own.Pixels;
	Wanted[Block * FBlocks::Size * FBlocks::Size] = 0x12;
	Wanted[Block * FBlocks::Size * FBlocks::Size + 1] = FBlocks::SkyPixel;
	CHECK(Now->Pixels == Wanted);
	CHECK(Now->Colours[5] == FColour{1, 2, 3});
	CHECK(Now->Sky == Own.Sky);

	const TResult<FFont> NewFont = LoadFont(Changed, "FONTMN2.0FN");
	REQUIRE(NewFont);
	for (std::size_t Letter = 0; Letter < FFont::LetterCount; ++Letter)
	{
		CHECK((Letter == Cell || (NewFont->Letters[Letter].Pixels == OwnFont.Letters[Letter].Pixels && NewFont->Letters[Letter].Width == OwnFont.Letters[Letter].Width)));
	}
	CHECK(NewFont->Letters[Cell].Width == 3);
	CHECK(NewFont->Letters[Cell].Pixels == std::vector<uint8>(6, 7));

	CHECK(Changed.Read("LEVEL0.000").Value().size() == 8);
	CHECK(Changed.Names("0.000") == Folder.Names("0.000"));
	CHECK(Changed.Mods()->Notes().empty());
}
