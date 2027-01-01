#include "Mods/GamePicture.h"
#include "Mods/ModFiles.h"
#include "Mods/Png.h"

#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>

using namespace Carrotus;
using namespace Carrotus::Mods;

namespace
{
	/** Numbers 0 to 15 dark to light, the others red to blue; 200 is the same black as 0. */
	FColourSet MadeColours()
	{
		FColourSet Colours{};
		for (std::size_t Number = 0; Number < Colours.size(); ++Number)
		{
			const auto Grey = static_cast<uint8>(Number * 17);
			Colours[Number] = Number < 16 ? FColour{Grey, Grey, Grey} : FColour{static_cast<uint8>(255 - Number), 10, static_cast<uint8>(Number)};
		}
		Colours[200] = {};
		return Colours;
	}

	/** Two cells of 4 by 3 pixels, the second of them half clear. */
	FGamePicture MadePicture()
	{
		FGamePicture Picture;
		Picture.Name = "things/001";
		Picture.Width = 8;
		Picture.Height = 3;
		Picture.Across = 2;
		Picture.Growth = EGrowth::AboutMiddle;
		Picture.Colours = MadeColours();
		Picture.OwnColours = Picture.Colours;
		Picture.Steady = NumbersBelow(128);
		Picture.Pixels = {0, 200, 2, 3, -1, -1, 6, 7, 8, 9, 10, 11, -1, -1, 14, 15, 16, 17, 18, 19, -1, -1, 22, 255};
		return Picture;
	}

	/** As a program saves it that knows nothing of numbers: every pixel with its own colour. */
	std::vector<uint8> WithoutNumbers(std::span<const uint8> File)
	{
		TResult<FPng> Read = ReadPng(File);
		REQUIRE(Read);
		Read->Numbers.clear();
		return WritePng(Read.Value());
	}
}

TEST_CASE("A picture put into a file and back is the same, number for number", "[Mods]")
{
	const FGamePicture Own = MadePicture();
	for (const bool bNumbered : {true, false})
	{
		const std::vector<uint8> File = bNumbered ? WriteFile(Own) : WithoutNumbers(WriteFile(Own));
		FGamePicture Back = Own;
		REQUIRE(!LayOver(Back, File, false));
		CHECK(Back.Pixels == Own.Pixels);
	}

	// All 256 numbers and a clear pixel are more than a palette holds.
	FGamePicture Full = Own;
	Full.Width = 257;
	Full.Height = 1;
	Full.Across = 1;
	Full.Pixels = {FGamePicture::Clear};
	for (int16 Number = 0; Number < 256; ++Number)
	{
		Full.Pixels.push_back(Number);
	}
	FGamePicture Back = Full;
	REQUIRE(!LayOver(Back, WriteFile(Full), false));
	CHECK(Back.Pixels == Full.Pixels);
}

TEST_CASE("A pixel painted anew takes the nearest of the steady colours", "[Mods]")
{
	const FGamePicture Own = MadePicture();
	TResult<FPng> Painted = ReadPng(WithoutNumbers(WriteFile(Own)));
	REQUIRE(Painted);
	Painted->Pixels[0] = {{250, 251, 252}};
	Painted->Pixels[1] = {{127, 10, 128}};
	Painted->Pixels[4] = {{1, 0, 0}};
	Painted->Pixels[2].Alpha = 0;
	FGamePicture Changed = Own;
	REQUIRE(!LayOver(Changed, WritePng(Painted.Value()), false));
	CHECK(Changed.Pixels[0] == 15);
	// The very colour is number 128, and 127 the nearest of those that keep still.
	CHECK(Changed.Pixels[1] == 127);
	CHECK(Changed.Pixels[4] == 0);
	CHECK(Changed.Pixels[2] == FGamePicture::Clear);
	CHECK(std::equal(Changed.Pixels.begin() + 5, Changed.Pixels.end(), Own.Pixels.begin() + 5));
}

TEST_CASE("A picture's cells grow about their middles", "[Mods]")
{
	const FGamePicture Own = MadePicture();
	const std::optional<FGamePicture> Grown = InSize(Own, 16, 5);
	REQUIRE(Grown);
	CHECK(Grown->Pixels[static_cast<std::size_t>(1 * 16 + 2)] == Own.Pixels[0]);
	CHECK(Grown->Pixels[static_cast<std::size_t>(3 * 16 + 8 + 5)] == Own.Pixels[2 * 8 + 7]);
	CHECK(std::ranges::count(Grown->Pixels, FGamePicture::Clear) == 16 * 5 - 18);
	const std::optional<FGamePicture> Back = InSize(*Grown, 8, 3);
	REQUIRE(Back);
	CHECK(Back->Pixels == Own.Pixels);

	CHECK(!InSize(Own, 15, 5));
	FGamePicture Fixed = Own;
	Fixed.Growth = EGrowth::None;
	const std::optional<FError> Failed = LayOver(Fixed, WriteFile(*Grown), false);
	REQUIRE(Failed);
	CHECK(Failed->Message.find("16 x 5") != std::string::npos);
	CHECK(Fixed.Pixels == Own.Pixels);
}

TEST_CASE("A file of changes holds what is new and nothing else", "[Mods]")
{
	const FGamePicture Own = MadePicture();
	CHECK(!WriteChanges(Own, Own));

	FGamePicture Changed = *InSize(Own, 12, 3);
	Changed.Pixels[2] = 5;
	Changed.Pixels[3] = FGamePicture::Clear;
	const std::optional<std::vector<uint8>> File = WriteChanges(Own, Changed);
	REQUIRE(File);
	const TResult<FPng> Seen = ReadPng(*File);
	REQUIRE(Seen);
	CHECK(std::ranges::count_if(Seen->Pixels, [](const FPngColour& Each) { return Each.Alpha != 0; }) == 2);

	for (const bool bNumbered : {true, false})
	{
		FGamePicture Made = Own;
		REQUIRE(!LayOver(Made, bNumbered ? *File : WithoutNumbers(*File), true));
		CHECK(Made.Width == 12);
		CHECK(Made.Pixels == Changed.Pixels);
	}
}

TEST_CASE("Colours come back from their file in the shades they had", "[Mods]")
{
	FColourSet Shades{};
	for (std::size_t Number = 0; Number < Shades.size(); ++Number)
	{
		Shades[Number] = {static_cast<uint8>(Number % 64), static_cast<uint8>(63 - Number % 64), static_cast<uint8>(Number / 4)};
	}
	const FColourSet Own = Shades;
	const FGamePalette Palette{"made", &Shades, true};
	const std::vector<uint8> File = WriteFile(Palette);
	Shades = {};
	REQUIRE(!LayOver(Palette, File));
	CHECK(Shades == Own);
}

TEST_CASE("Files are found by the numbers their names begin with", "[Mods]")
{
	CHECK(FModFiles::Key("pictures/Sprites/000-Diamondus/017-turtle") == "pictures/sprites/0/17");
	CHECK(FModFiles::Key("pictures/sprites/0/17") == "pictures/sprites/0/17");
	CHECK(FModFiles::Key("pictures/sprites/2nd/x3") == "pictures/sprites/2nd/x3");
	CHECK(FModFiles::Key("files/LEVEL0.000") == "files/level0.000");
	CHECK(FModFiles::Key("files/001-x.j2t") == "files/001-x.j2t");
}

TEST_CASE("Mods lie over each other and the player's own files over all", "[Mods]")
{
	const Tests::FScratchFolder Folder("ModFiles");
	const FGamePicture Own = MadePicture();
	const auto Text = [](const std::vector<uint8>& Bytes) { return std::string(Bytes.begin(), Bytes.end()); };
	FGamePicture First = Own;
	First.Pixels[0] = 5;
	First.Pixels[1] = 5;
	FGamePicture Second = Own;
	Second.Pixels[1] = 6;
	FGamePicture Third = Own;
	Third.Pixels[3] = 7;
	Folder.Write("a/pictures/things/001-first.png", Text(WriteFile(First)));
	Folder.Write("b/pictures/things/1.changes.png", Text(*WriteChanges(Own, Second)));
	Folder.Write("c/pictures/things/001.changes.PNG", Text(*WriteChanges(Own, Third)));
	Folder.Write("c/original/pictures/things/001.png", Text(WriteFile(Own)));
	Folder.Write("c/pictures/things/002.png", "no picture");

	const std::array Folders{Folder.Path / "a", Folder.Path / "missing", Folder.Path / "b", Folder.Path / "c"};
	const std::shared_ptr<const FModFiles> Files = FModFiles::Gather(Folders);
	REQUIRE(Files);
	CHECK(Files->HasUnder("pictures/things"));
	CHECK(!Files->HasUnder("pictures/thing"));
	CHECK(Files->For("pictures/things/001").size() == 3);

	std::vector<int16> Got;
	FGamePicture Picture = Own;
	Picture.Put = [&Got](const FGamePicture& Made) { Got = Made.Pixels; };
	FGamePicture Broken = Own;
	Broken.Name = "things/002";
	Broken.Put = [](const FGamePicture&) { FAIL("a file that is no picture was taken"); };
	Files->PutOver({Picture, Broken});
	std::vector<int16> Wanted = Own.Pixels;
	Wanted[0] = 5;
	Wanted[1] = 6;
	Wanted[3] = 7;
	CHECK(Got == Wanted);
	REQUIRE(Files->Notes().size() == 1);
	CHECK(Files->Notes()[0].find("002.png: it is not a PNG") != std::string::npos);

	CHECK(FModFiles::Gather(std::array{Folder.Path / "missing"}) == nullptr);
}
