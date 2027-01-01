#include "Episodes/LevelText.h"
#include "Support/OwnCharacter.h"

#include <array>
#include <charconv>

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Episodes;

namespace
{
	FCellWords Numbers()
	{
		return {[](uint32 Cell) { return std::to_string(Cell); }, [](std::string_view Text) -> std::optional<uint32> {
					uint32 Number = 0;
					const auto Read = std::from_chars(Text.data(), Text.data() + Text.size(), Number);
					return Read.ec == std::errc() && Read.ptr == Text.data() + Text.size() ? std::optional(Number) : std::nullopt;
				}};
	}

	FLevelText TextFrom(std::string_view File) { return FLevelText(std::span(reinterpret_cast<const uint8*>(File.data()), File.size())); }
}

TEST_CASE("Only the cells that are otherwise are written, row by row", "[Episodes]")
{
	const std::array<uint32, 15> Was{1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0};
	const std::array<uint32, 15> Is{1, 1, 7, 1, 1, 2, 2, 2, 2, 2, 9, 9, 9, 0, 4};
	const std::string Lines = WriteCells(5, Was, Is, Numbers());
	CHECK(Lines == "0: .*2 7\n2: 9*3 . 4\n");

	std::array<uint32, 15> Again = Was;
	CHECK(ReadCells(Lines, 5, Again, Numbers()) == 0);
	CHECK(Again == Is);
}

TEST_CASE("Cells that make no sense leave the others where they belong", "[Episodes]")
{
	std::array<uint32, 10> Cells{};
	CHECK(ReadCells("0: 1 what 3\n1: 5*2 6*9 7\n", 5, Cells, Numbers()) == 2);
	CHECK(Cells == std::array<uint32, 10>{1, 0, 3, 0, 0, 5, 5, 0, 0, 0});

	SECTION("nor do rows that are not there, or are no rows")
	{
		CHECK(ReadCells("2: 8\n-1: 8\nhello\n1: 8*x\n:\n", 5, Cells, Numbers()) == 5);
		CHECK(Cells[0] == 1);
		CHECK(Cells[5] == 5);
	}
}

TEST_CASE("A level's file keeps what the port does not know, and in its order", "[Episodes]")
{
	FLevelText Text = TextFrom("\xef\xbb\xbf# Mine\r\nname = \"One\"\r\nof later = \"yes\"\r\nmusic = song\r\n\r\n[later]\r\n1 2 3\r\n[tiles]\r\n0: 4\r\n1: 5\r\n");
	CHECK(Text.Word("name") == "One");
	CHECK(Text.Word("music") == "song");
	CHECK_FALSE(Text.Word("nothing"));
	CHECK(Text.Section("tiles") == "0: 4\n1: 5\n");
	CHECK(Text.Section("nothing").empty());

	Text.SetWord("name", "Tw\xf6");
	Text.DropWord("music");
	Text.SetWord("start", "1, 2");
	Text.SetSection("tiles", "");
	Text.SetSection("events", "3: 1\n");
	CHECK(Tests::TextOf(Text.Write("# Heading\n")) == "# Heading\nname = \"Tw\xc3\xb6\"\nof later = \"yes\"\nstart = \"1, 2\"\n\n[later]\n1 2 3\n\n[events]\n3: 1\n");
}
