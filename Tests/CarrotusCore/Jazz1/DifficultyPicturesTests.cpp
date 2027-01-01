#include "Guests/DifficultyPictures.h"
#include "Support/FirstShell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>

using namespace Carrotus;
using namespace Carrotus::Tests::FirstShell;

namespace
{
	constexpr int32 PageWidth = Jazz1::FMenuPictures::PageWidth;
	constexpr int32 QuarterWidth = PageWidth / 2;
	constexpr int32 QuarterHeight = Jazz1::FMenuPictures::PageHeight / 2;

	std::vector<uint8> QuarterOf(const Jazz1::FDifficultyPictures& Pictures, int32 Difficulty)
	{
		std::vector<uint8> Quarter;
		for (int32 Y = 0; Y < QuarterHeight; ++Y)
		{
			const auto Row = Pictures.Page.begin() + (Difficulty / 2 * QuarterHeight + Y) * PageWidth + Difficulty % 2 * QuarterWidth;
			Quarter.insert(Quarter.end(), Row, Row + QuarterWidth);
		}
		return Quarter;
	}
}

TEST_CASE("Whoever comes from the second game has their own pictures beside the choice of the difficulty", "[Jazz1][Menus][Guests]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Guests::FGuestGames Games(*Tests::PlayerGames().Find(EEdition::Jazz2), *Tests::PlayerGames().Find(EEdition::Jazz1));
	const TResult<Jazz1::FMenuPictures> Menu = Jazz1::ReadMenuPictures(Folder.Read("MENU.000").Value());
	REQUIRE(Menu);
	const Jazz1::FDifficultyPictures& Own = Menu.Value().Difficulties;
	std::vector<std::vector<uint8>> Easiest;
	for (const Jazz1::EHero Hero : {Jazz1::EHero::Spaz, Jazz1::EHero::Lori, Jazz1::EHero::SecondJazz})
	{
		CAPTURE(static_cast<int32>(Hero));
		const TResult<Jazz1::FDifficultyPictures> Read = ReadDifficultyPictures(Games, Hero, Own);
		REQUIRE(Read);
		const Jazz1::FDifficultyPictures& Pictures = Read.Value();
		REQUIRE(Pictures.Page.size() == std::size_t{PageWidth} * Jazz1::FMenuPictures::PageHeight);
		// The page's other numbers stay as they are: the background shows through the first of them, and the window is drawn with some.
		constexpr std::size_t First = 80;
		constexpr std::size_t End = 208;
		CHECK(std::ranges::all_of(Pictures.Page, [](uint8 Number) { return Number == 0 || (Number >= First && Number < End); }));
		CHECK(std::equal(Own.Colours.begin(), Own.Colours.begin() + First, Pictures.Colours.begin()));
		CHECK(std::equal(Own.Colours.begin() + End, Own.Colours.end(), Pictures.Colours.begin() + End));
		CHECK(std::ranges::all_of(Pictures.Colours, [](const FColour& Colour) { return std::ranges::max(Colour) < 64; }));
		for (int32 Difficulty = 0; Difficulty < 4; ++Difficulty)
		{
			CAPTURE(Difficulty);
			const std::vector<uint8> Quarter = QuarterOf(Pictures, Difficulty);
			CHECK(std::ranges::count_if(Quarter, [](uint8 Number) { return Number != 0; }) > 1500);
			// All of it is within what the page shows of a quarter, and beside the frame around the choices.
			const int32 EndOfFrame = 0x50 - Pictures.Wider + 0x10 + 0x3c;
			const int32 Left = 20 + std::max(EndOfFrame - (0xf2 + Pictures.Wider - 0x72), 0);
			for (std::size_t Place = 0; Place < Quarter.size(); ++Place)
			{
				const auto X = static_cast<int32>(Place % QuarterWidth);
				const auto Y = static_cast<int32>(Place / QuarterWidth);
				const bool bIsSeen = X >= Left && X < 20 + 112 && Y < 98;
				if (Quarter[Place] != 0 && !bIsSeen)
				{
					FAIL_CHECK("a pixel at " << X << ", " << Y);
				}
			}
		}
		CHECK(QuarterOf(Pictures, 0) != QuarterOf(Pictures, 1));
		CHECK(QuarterOf(Pictures, 1) != QuarterOf(Pictures, 2));
		CHECK(QuarterOf(Pictures, 2) == QuarterOf(Pictures, 3));
		Easiest.push_back(QuarterOf(Pictures, 0));
	}
	CHECK(Easiest[0] != Easiest[1]);
	CHECK(Easiest[1] != Easiest[2]);
}
