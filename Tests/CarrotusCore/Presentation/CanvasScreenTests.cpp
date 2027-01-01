#include "Presentation/CanvasScreen.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;

namespace
{
	FColouredPicture PictureOf(int32 Width, int32 Height, uint8 Number)
	{
		return {Width, Height, std::vector<uint8>(static_cast<std::size_t>(Width * Height), Number), {}};
	}
}

TEST_CASE("Pictures over a canvas take the places of those as large from before", "[Presentation]")
{
	const std::vector<uint8> Page(320 * 200, 1);
	FCanvasScreen Screen;
	const auto Show = [&](std::initializer_list<FColouredPicture> Over)
	{
		Screen.Show(Page, 320, 200, 320);
		for (const FColouredPicture& Each : Over)
		{
			Screen.PutOver(Each, 0, 0, 0x100, FInk::Clearing(0));
		}
		const FFrame& Frame = Screen.Frame();
		REQUIRE(Frame.Items.size() == Over.size() + 1);
		REQUIRE(Frame.Colours.size() == Over.size() + 1);
		std::size_t Item = 1;
		for (const FColouredPicture& Each : Over)
		{
			CHECK(Screen.Sheet().Copy(Frame.Items[Item].Image) == Each.Pixels);
			CHECK(Frame.Items[Item].Ink.Colours == Item);
			++Item;
		}
	};
	Show({PictureOf(20, 10, 2)});
	const uint32 First = Screen.SheetCount();
	// Another comes before it, goes and comes again: the sheet grows by it only once.
	Show({PictureOf(30, 40, 3), PictureOf(20, 10, 4)});
	CHECK(Screen.SheetCount() == First + 1);
	for (uint8 Time = 0; Time < 10; ++Time)
	{
		Show({PictureOf(20, 10, Time)});
		Show({PictureOf(30, 40, Time), PictureOf(20, 10, 7)});
	}
	CHECK(Screen.SheetCount() == First + 1);
	CHECK(Screen.Sheet().ImageCount() == 3);
	// Two that are as large are two.
	Show({PictureOf(20, 10, 5), PictureOf(20, 10, 6)});
	CHECK(Screen.SheetCount() == First + 2);
}
