#include "Presentation/SheetSent.h"

#include <catch_amalgamated.hpp>

#include <array>

using namespace Carrotus;

namespace
{
	constexpr std::array<uint8, 4> Pixels{1, 2, 3, 4};

	bool IsSame(const FImageSheet::FPlace& A, const FImageSheet::FPlace& B)
	{
		return A.X == B.X && A.Y == B.Y && A.Width == B.Width && A.Height == B.Height;
	}
}

TEST_CASE("A sheet goes to the card whole, and then only what changed on it", "[Presentation]")
{
	FImageSheet Sheet;
	const int32 First = Sheet.Add(2, 2, Pixels);
	const int32 Second = Sheet.Add(2, 2, Pixels);
	FSheetSent Sent;
	CHECK(Sent.Take(Sheet, 1).bIsAnother);
	const FSheetSent::FNews Nothing = Sent.Take(Sheet, 1);
	CHECK_FALSE(Nothing.bIsAnother);
	CHECK(Nothing.Places.empty());

	Sheet.Replace(Second, Pixels);
	const FSheetSent::FNews Replaced = Sent.Take(Sheet, 1);
	CHECK_FALSE(Replaced.bIsAnother);
	REQUIRE(Replaced.Places.size() == 1);
	CHECK(IsSame(Replaced.Places[0], Sheet.Place(Second)));

	Sheet.Replace(First, Pixels);
	const int32 Third = Sheet.Add(2, 2, Pixels);
	const FSheetSent::FNews Both = Sent.Take(Sheet, 1);
	REQUIRE(Both.Places.size() == 2);
	CHECK(IsSame(Both.Places[0], Sheet.Place(First)));
	CHECK(IsSame(Both.Places[1], Sheet.Place(Third)));
	CHECK(Sent.Take(Sheet, 1).Places.empty());
}

TEST_CASE("A sheet that has grown, or has another number, goes to the card whole", "[Presentation]")
{
	FImageSheet Sheet;
	Sheet.Add(2, 2, Pixels);
	FSheetSent Sent;
	Sent.Take(Sheet, 1);
	CHECK(Sent.Take(Sheet, 2).bIsAnother);
	Sheet.Add(FImageSheet::Width, 1, std::vector<uint8>(static_cast<std::size_t>(FImageSheet::Width)));
	CHECK(Sent.Take(Sheet, 2).bIsAnother);
	CHECK_FALSE(Sent.Take(Sheet, 2).bIsAnother);
}

TEST_CASE("The pictures of a step go to the card with each step", "[Presentation]")
{
	FImageSheet Sheet;
	Sheet.Add(2, 2, Pixels);
	Sheet.SetAside(4);
	FSheetSent Sent;
	Sent.Take(Sheet, 1);
	Sheet.ClearAside();
	Sheet.AddAside(2, 2, Pixels);
	const FSheetSent::FNews News = Sent.Take(Sheet, 1);
	CHECK_FALSE(News.bIsAnother);
	REQUIRE(News.Places.size() == 1);
	CHECK(IsSame(News.Places[0], {0, 2, FImageSheet::Width, 2}));
	CHECK(Sent.Take(Sheet, 1).Places.empty());
	Sheet.ClearAside();
	CHECK(Sent.Take(Sheet, 1).Places.empty());
}
