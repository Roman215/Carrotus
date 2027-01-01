#include "Jazz2/Formats/VideoFile.h"

#include "Foundation/Crc32.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Jazz2;

// The checksums are the original's values, made by the oracle: over every picture and its colours, one after another.

TEST_CASE("Every video of Jazz Jackrabbit 2 shows what the original shows", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	struct FRow
	{
		std::string_view Name;
		int32 Width;
		int32 Height;
		int32 Pictures;
		uint32 Checksum;
	};
	const auto Row = GENERATE(values<FRow>({
		{"Logo.j2v", 640, 480, 123, 0x3fd7af44},
		{"P2.j2v", 640, 480, 100, 0xf4b3ef98},
		{"Avalon.j2v", 640, 480, 20, 0xba37b340},
		{"Intro.j2v", 640, 480, 812, 0x2cfbbdfc},
		{"Ending.j2v", 640, 480, 1612, 0x0764c4a4},
	}));
	CAPTURE(Row.Name);
	const TResult<std::vector<uint8>> Bytes = Folder.Read(Row.Name);
	REQUIRE(Bytes);
	TResult<FVideo> Video = FVideo::Open(Bytes.Value());
	REQUIRE(Video);
	CHECK(Video->Width() == Row.Width);
	CHECK(Video->Height() == Row.Height);
	CHECK(Video->PictureCount() == Row.Pictures);
	uint32 Sum = 0;
	while (Video->Next())
	{
		const auto Colours = std::span(reinterpret_cast<const uint8*>(Video->Colours().data()), sizeof(FColourSet));
		Sum = Crc32(Colours, Crc32(Video->Pixels(), Sum));
	}
	CHECK(Video->PicturesShown() == Row.Pictures);
	CHECK(Sum == Row.Checksum);
}

TEST_CASE("A video that is cut off or changed is told as such", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	TResult<std::vector<uint8>> Bytes = Folder.Read("Logo.j2v");
	REQUIRE(Bytes);
	SECTION("cut off")
	{
		CHECK_FALSE(FVideo::Open(std::span(Bytes.Value()).first(Bytes->size() / 2)));
	}
	SECTION("changed")
	{
		for (std::size_t Place = 2000; Place < Bytes->size(); Place += 997)
		{
			Bytes.Value()[Place] ^= 0x55;
		}
		TResult<FVideo> Video = FVideo::Open(Bytes.Value());
		int32 Pictures = 0;
		while (Video && Video->Next())
		{
			++Pictures;
		}
		CHECK((!Video || Pictures < Video->PictureCount()));
	}
}
