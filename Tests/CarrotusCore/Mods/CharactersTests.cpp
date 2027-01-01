#include "Mods/Characters.h"
#include "Mods/ModFiles.h"
#include "Mods/OwnColours.h"

#include "Support/ScratchFolder.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <array>

using namespace Carrotus;
using namespace Carrotus::Mods;

namespace
{
	std::string Text(const std::vector<uint8>& Bytes) { return {Bytes.begin(), Bytes.end()}; }

	/** A row of pixels, which the game paints in 1 and 2 of the four numbers below 5 that stay the same. */
	FGamePicture RowOf(std::vector<int16> Pixels)
	{
		FGamePicture Row;
		Row.Name = "row";
		Row.Width = static_cast<int32>(Pixels.size());
		Row.Height = 1;
		Row.Pixels = std::move(Pixels);
		for (std::size_t Number = 0; Number < Row.Colours.size(); ++Number)
		{
			Row.Colours[Number] = {static_cast<uint8>(Number), static_cast<uint8>(Number), static_cast<uint8>(Number)};
		}
		Row.OwnColours = Row.Colours;
		Row.Steady = NumbersBelow(5);
		return Row;
	}
}

TEST_CASE("The characters of a player and their mods are found by their folders", "[Mods]")
{
	const Tests::FScratchFolder Player("Characters");
	Player.Write("Characters/Zip/character.txt", Text(WriteCharacter("Zip the Fox", EPlaysLike::Spaz)));
	Player.Write("Characters/No One/pictures/something.png", "");
	Player.Write("Mods/A/characters/zip/character.txt", Text(WriteCharacter("Another Zip", EPlaysLike::Lori)));
	Player.Write("Mods/A/characters/Ann/character.txt", "name = \"Ann\xc3\xa9\"\r\nplays like = jazz 1\r\n");
	Player.Write("Mods/A/characters/Ann/sounds/57/3.wav", "");
	Player.Write("Mods/B/characters/Bob/character.txt", "plays like = nobody\n");

	const FCast All = FCast::Find(Player.Path, {});
	REQUIRE(All.Count() == 3);
	CHECK(All.Get(1)->Name == "Ann\xe9");
	CHECK(All.Get(1)->Base == EPlaysLike::FirstJazz);
	REQUIRE(All.Get(1)->Files != nullptr);
	CHECK(All.Get(1)->Files->HasUnder("sounds/057-jazz-voice"));
	CHECK(All.Get(2)->Name == "Bob");
	CHECK(All.Get(2)->Base == EPlaysLike::Jazz);
	CHECK(All.Get(3)->Name == "Zip the Fox");
	CHECK(All.Get(3)->Base == EPlaysLike::Spaz);
	CHECK(All.Get(0) == nullptr);
	CHECK(All.Get(4) == nullptr);
	CHECK(All.NumberOf("ZIP") == 3);
	CHECK(All.NumberOf("No One") == 0);
	CHECK(All.NumberOf("") == 0);
	CHECK(All.KeyOf(3) == "Zip");
	CHECK(All.KeyOf(0).empty());

	const FCast OfMods = FCast::Find(Player.Path, {.bOwnFiles = false, .Off = {"B"}});
	REQUIRE(OfMods.Count() == 2);
	CHECK(OfMods.Get(2)->Name == "Another Zip");
	CHECK(FCast::Find({}, {}).Count() == 0);
}

TEST_CASE("Colours that a game lacks get numbers none of its pictures has", "[Mods]")
{
	constexpr FColour Red{200, 0, 0};
	constexpr FColour Rose{204, 0, 8};
	constexpr FColour Blue{0, 0, 200};
	const FGamePicture Row = RowOf({1, 2, 8, FGamePicture::Clear, 1, 1, 1});
	FGamePicture Painted = Row;
	Painted.Pixels = {1, 20, 8, 3, 21, 22, FGamePicture::Clear};
	Painted.OwnColours[20] = Red;
	Painted.OwnColours[21] = Rose;
	Painted.OwnColours[22] = Blue;
	const Tests::FScratchFolder Files("OwnColours");
	Files.Write("pictures/row.png", Text(WriteFile(Painted)));
	const std::shared_ptr<const FModFiles> Found = FModFiles::Gather(std::array{Files.Path});

	const auto Lay = [&](FColourNumbers Free) {
		std::vector<FGamePicture> Pictures{Row};
		FOwnColours Colours;
		Colours.Collect(*Found, Pictures);
		Colours.Settle(Free);
		Colours.GiveTo(Pictures);
		const FGamePicture Laid = *Found->Laid(Pictures[0]);
		const FColourSet Seen = Colours.In(Row.Colours);
		CHECK((Colours.AtNumbers() & ~Free).none());
		CHECK_FALSE(Colours.AtNumbers()[8]);
		// What the game has keeps its number, even one that is none of those to paint in.
		CHECK(Laid.Pixels[0] == 1);
		CHECK(Laid.Pixels[2] == 8);
		CHECK(Laid.Pixels[3] == 3);
		CHECK(Laid.Pixels[6] == FGamePicture::Clear);
		std::array<FColour, 3> Shown{};
		std::ranges::transform(std::array{1, 4, 5}, Shown.begin(), [&](std::size_t At) { return Seen[static_cast<std::size_t>(Laid.Pixels[At])]; });
		return Shown;
	};
	CHECK(Lay(~NumbersBelow(5)) == std::array{Red, Rose, Blue});
	// With two numbers for three colours the two that are alike share one.
	const std::array<FColour, 3> Shared = Lay(NumbersBelow(11) & ~NumbersBelow(8));
	CHECK(Shared[0] == FColour{202, 0, 4});
	CHECK(Shared[1] == Shared[0]);
	CHECK(Shared[2] == Blue);
	// Without any they become the nearest of the game's.
	CHECK(Lay({})[2] == FColour{4, 4, 4});
}
