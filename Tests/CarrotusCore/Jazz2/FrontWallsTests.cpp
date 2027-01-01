#include "Jazz2/Picture/FrontWalls.h"
#include "Presentation/FrameLayout.h"
#include "Presentation/FrameRaster.h"
#include "Support/BuiltLevel.h"
#include "Support/Jazz2Game.h"

#include <algorithm>
#include <array>
#include <catch_amalgamated.hpp>
#include <memory>
#include <ranges>

using namespace Carrotus;
using namespace Carrotus::Jazz2;
using namespace Carrotus::Tests::Built;

namespace
{
	constexpr int32 Front = PlayLayer - 1;
	constexpr int32 TileUnits = TileSize * 0x10000;
	constexpr uint32 Tube = 0xce;

	/** A room under the ground with a hollow beside it that only its wall in front hides, and another hollow nobody gets to. */
	FPlayWorld MakeRooms()
	{
		FPlayWorld World = MakeLevel(200, 90);
		AddLayer(World, Front);
		Build(World, {10, 10, 160, 60}, Stone);
		Build(World, {25, 25, 60, 20}, Nothing);
		Build(World, {110, 25, 20, 20}, Nothing);
		EventAt(World, 30, 30) = Start;
		Build(World, {60, 20, 90, 30}, Stone, Front);
		return World;
	}

	FColourRaster Draw(const FPlayPicture& Picture)
	{
		FFrameLayout Layout;
		Layout.LayOut(Picture.Latest(), nullptr, 1.0, Picture.Sheet(), {1, 1});
		FColourRaster Raster;
		DrawFrame(Layout, Picture.Latest(), Picture.Sheet(), {1, 1}, Raster);
		return Raster;
	}
}

TEST_CASE("Only where a rabbit gets to are the second game's walls in front seen through", "[Jazz2]")
{
	const FPlayWorld World = MakeRooms();
	const FFrontWalls Walls(World);
	for (int32 TileY = 0; TileY < World.TileRows(); ++TileY)
	{
		for (int32 TileX = 0; TileX < World.TileColumns(); ++TileX)
		{
			CAPTURE(TileX, TileY);
			REQUIRE(Walls.Has(Front, TileX, TileY) == (TileX >= 60 && TileX < 85 && TileY >= 25 && TileY < 45));
			REQUIRE_FALSE(Walls.Has(PlayLayer, TileX, TileY));
		}
	}
}

TEST_CASE("What is painted beside a see-through wall goes with it, and what stands alone stays", "[Jazz2]")
{
	FPlayWorld World = MakeRooms();
	Build(World, {59, 25, 1, 20}, Leaf, Front);
	Build(World, {40, 30, 5, 5}, Leaf, Front);
	Build(World, {70, 35, 1, 1}, Leaf, Front);
	const FFrontWalls Walls(World);
	CHECK(Walls.Has(Front, 59, 30));
	CHECK(Walls.Has(Front, 70, 35));
	CHECK_FALSE(Walls.Has(Front, 42, 32));
}

TEST_CASE("The pipes a rabbit is shot through are no walls one sees through", "[Jazz2]")
{
	FPlayWorld World = MakeRooms();
	constexpr uint32 Right = 16;
	constexpr uint32 Up = static_cast<uint32>(-16) & 0x7f;
	EventAt(World, 62, 40) = Tube | Right << EventWord::ParameterShift;
	EventAt(World, 75, 40) = Tube | Up << (EventWord::ParameterShift + 7);
	const FFrontWalls Walls(World);
	for (const int32 TileX : {62, 68, 75})
	{
		CHECK_FALSE(Walls.Has(Front, TileX, 40));
	}
	CHECK_FALSE(Walls.Has(Front, 75, 30));
	CHECK(Walls.Has(Front, 61, 40));
	CHECK(Walls.Has(Front, 68, 39));
	CHECK(Walls.Has(Front, 76, 30));
}

TEST_CASE("Whoever is behind a wall of the second game is seen once passages are see-through, and not before", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FPlayWorld World = Tests::LoadLevel(Game, "colon1");
	const auto State = std::make_unique<FPlayState>();
	const std::array Entrants{FEntrant{}};
	BeginLevel(World, *State, Entrants);
	FPlayOutput Output;
	State->Players[0].CameraX = 160 * TileUnits;
	State->Players[0].CameraY = 24 * TileUnits;
	FPicture Shown;
	Shown.Frame = World.Bank.Animation(World.Bank.First(AnimationSet::Jazz)).FirstFrame;
	Shown.Y = 34 * TileUnits;
	FPlayPicture Picture(World, Tests::ReadArt(Game));
	Picture.SetAmbientLight(false);
	const auto SeenAt = [&](int32 TileX) {
		Shown.X = TileX * TileUnits;
		Output.Pictures = {Shown};
		Picture.BeginAnew();
		Picture.Step(*State, Output);
		return Draw(Picture).Pixels;
	};
	const auto CountOther = [](const std::vector<FColour>& One, const std::vector<FColour>& Other) {
		return std::ranges::count(std::views::iota(std::size_t{0}, One.size()), true, [&](std::size_t Pixel) { return One[Pixel] != Other[Pixel]; });
	};
	// The wall has a crack or two.
	constexpr std::ptrdiff_t MostInCracks = 40;
	const std::vector<FColour> Covered = SeenAt(174);
	CHECK(CountOther(SeenAt(175), Covered) <= MostInCracks);
	Picture.SeeThroughPassages(true);
	const std::vector<FColour> Open = SeenAt(174);
	CHECK(CountOther(Open, SeenAt(175)) > 500);
	Picture.SeeThroughPassages(false);
	CHECK((SeenAt(174) == Covered));
}
