#include "Jazz2/Picture/HiddenTiles.h"
#include "Support/BuiltLevel.h"
#include "Support/Jazz2Game.h"

#include <algorithm>
#include <array>
#include <catch_amalgamated.hpp>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Jazz2;
using namespace Carrotus::Tests::Built;

namespace
{
	constexpr int32 WideView = 1708;
	constexpr int32 UsualRows = 480;
	constexpr int32 TileUnits = TileSize * 0x10000;

	/** Those of some tiles that a wide view shows otherwise than the level has them. */
	int32 CountCovered(const FPlayWorld& World, const FBox& Tiles)
	{
		constexpr uint16 Unlike = 0xfffe;
		const FHiddenTiles Hidden(World);
		int32 Covered = 0;
		for (int32 Cell = 0; Cell < Tiles.Width * Tiles.Height; ++Cell)
		{
			Covered += Hidden.Shown(Tiles.X + Cell % Tiles.Width, Tiles.Y + Cell / Tiles.Width, Unlike) != Unlike ? 1 : 0;
		}
		return Covered;
	}
}

TEST_CASE("Behind the walls of a room of the second game there is more wall, and what was left there is gone", "[Jazz2]")
{
	FPlayWorld World = MakeLevel(200, 90);
	const FBox Room{25, 25, 50, 20};
	Build(World, {10, 10, 80, 50}, Stone);
	Build(World, Room, Nothing);
	Build(World, {140, 60, 3, 3}, Leaf);
	World.Level.Events[static_cast<std::size_t>(30 * World.TileColumns() + 40)] = Start;
	const FHiddenTiles Hidden(World);
	for (int32 TileY = 0; TileY < World.TileRows(); ++TileY)
	{
		for (int32 TileX = 0; TileX < World.TileColumns(); ++TileX)
		{
			const bool bInRoom = TileX >= Room.X && TileX < Room.X + Room.Width && TileY >= Room.Y && TileY < Room.Y + Room.Height;
			CAPTURE(TileX, TileY);
			REQUIRE(Hidden.Shown(TileX, TileY, TileAt(World, TileX, TileY)) == (bInRoom ? Nothing : Stone));
		}
	}
}

TEST_CASE("An opening the original shows stays open, though the ground goes on around it", "[Jazz2]")
{
	FPlayWorld World = MakeLevel(200, 90);
	Build(World, {10, 10, 80, 50}, Stone);
	Build(World, {25, 25, 50, 20}, Nothing);
	// The wall is thin here, and an emptiness lies behind it.
	Build(World, {77, 30, 13, 10}, Nothing);
	World.Level.Events[static_cast<std::size_t>(30 * World.TileColumns() + 40)] = Start;
	const FHiddenTiles Hidden(World);
	CHECK(Hidden.Shown(78, 35, Nothing) == Nothing);
	CHECK(Hidden.Shown(110, 35, Nothing) == Stone);
	CHECK(Hidden.Shown(110, 5, Nothing) == Stone);
}

TEST_CASE("Where the second game's levels end in nothing behind their walls, the walls go on", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const auto CountIn = [&Game](std::string_view Name) {
		const FPlayWorld World = Tests::LoadLevel(Game, Name);
		return CountCovered(World, {0, 0, World.TileColumns(), World.TileRows()});
	};
	for (const std::string_view Name : {"easter1", "haunted2", "hell2", "labrat3", "psych3", "race1", "race2"})
	{
		CAPTURE(Name);
		CHECK(CountIn(Name) > 5000);
	}
	// Streets under an open sky, and outer walls that end where everybody sees it.
	for (const std::string_view Name : {"medivo2", "share3", "town1", "tube1"})
	{
		CAPTURE(Name);
		CHECK(CountIn(Name) == 0);
	}
	// The sky over the castle, which nobody gets to, is no hole in its walls.
	CHECK(CountCovered(Tests::LoadLevel(Game, "castle1"), {128, 0, 62, 21}) == 0);
}

TEST_CASE("Hardly any of what a wide view hides is more than at the rim of the original's", "[Jazz2]")
{
	constexpr int32 MostTiles = 20;
	constexpr int32 Rim = 4;
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const auto State = std::make_unique<FPlayState>();
	FPlayOutput Output;
	for (const std::string_view Name : {"battle2", "beach", "carrot1", "castle1", "castle1n", "colon2", "damn2", "diam3", "easter1", "easter3", "haunted2", "haunted3", "hell2",
			 "jung2", "labrat3", "psych3", "race1", "race2", "race3", "share1", "trainer", "tube2"})
	{
		CAPTURE(Name);
		FPlayWorld World = Tests::LoadLevel(Game, Name);
		const FHiddenTiles Hidden(World);
		const std::array Entrants{FEntrant{}};
		BeginLevel(World, *State, Entrants);
		std::vector<bool> Seen(static_cast<std::size_t>(World.TileColumns() * World.TileRows()));
		for (const FPlayerInput& Input : Tests::HeldKeys(5, 1500))
		{
			StepGame(World, *State, Output, std::span(&Input, 1));
			const int32 Left = State->Players[0].CameraX / TileUnits;
			const int32 Top = State->Players[0].CameraY / TileUnits;
			for (int32 TileY = Top + Rim; TileY <= std::min(Top + UsualRows / TileSize - Rim, World.TileRows() - 1); ++TileY)
			{
				for (int32 TileX = Left + Rim; TileX <= std::min(Left + FPlayWorld::UsualWidth / TileSize - Rim, World.TileColumns() - 1); ++TileX)
				{
					constexpr uint16 Unlike = 0xfffe;
					const std::size_t Place = static_cast<std::size_t>(TileY * World.TileColumns() + TileX);
					Seen[Place] = Seen[Place] || Hidden.Shown(TileX, TileY, Unlike) != Unlike;
				}
			}
		}
		CHECK(std::ranges::count(Seen, true) <= MostTiles);
	}
}

TEST_CASE("Only a view larger than the original's has the walls that go on", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	FPlayWorld World = Tests::LoadLevel(Game, "labrat3");
	const auto State = std::make_unique<FPlayState>();
	const std::array Entrants{FEntrant{}};
	BeginLevel(World, *State, Entrants);
	const auto CountTiles = [&](int32 Width) {
		FitViews(World, *State, Width, UsualRows, true);
		// Behind the level's outer wall.
		State->Players[0].CameraX = 160 * TileUnits;
		State->Players[0].CameraY = 20 * TileUnits;
		FPlayPicture Picture(World, Tests::ReadArt(Game));
		Picture.Step(*State, {});
		return std::ranges::count_if(Picture.Latest().Items, [](const FFrameItem& Item) { return Item.Layer == PlayLayer; });
	};
	CHECK(CountTiles(FPlayWorld::UsualWidth) == 0);
	CHECK(CountTiles(WideView) >= WideView / TileSize * (UsualRows / TileSize));
}
