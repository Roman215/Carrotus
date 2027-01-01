#include "Support/FirstThingKinds.h"

#include <algorithm>
#include <map>

using namespace Carrotus;
using namespace Carrotus::Tests;
using namespace Carrotus::Tests::Lent;

namespace
{
	constexpr int32 Tile = FHostLevel::TileSize;
	constexpr int32 Row = FHostLevel::Row;

	/** Where in its tiles a floor begins, and how thick it is. */
	struct FFloor
	{
		int32 From;
		int32 Rows;
	};

	/** Where the feet of all that is awake are, by the column of its tile. */
	std::map<int32, int32> FeetIn(const FHostLevel& Level)
	{
		std::map<int32, int32> Feet;
		for (const Guests::FFirstRegion& Region : Level.State->First.Regions)
		{
			for (std::size_t Index = 0; Index < Region.Play.Objects.size(); ++Index)
			{
				if (Region.Play.ObjectUsed[Index] != 0)
				{
					const Jazz1::FObject& Object = Region.Play.Objects[Index];
					Feet[Region.TileX + Object.TileX] = Region.Top() + Object.HomeY + Tile;
				}
			}
		}
		return Feet;
	}

	/** How far to either side the only thing that is awake gets from where it is first seen. */
	int32 WayOf(FHostLevel& Level, int32 Steps)
	{
		int32 First = Level.Width * Tile;
		int32 Last = 0;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Level.Step();
			for (const Guests::FFirstRegion& Region : Level.State->First.Regions)
			{
				for (std::size_t Index = 0; Index < Region.Play.Objects.size(); ++Index)
				{
					if (Region.Play.ObjectUsed[Index] != 0)
					{
						const int32 X = Region.Left() + Region.Play.Objects[Index].X * Jazz1::PixelsPerColumn;
						First = std::min(First, X);
						Last = std::max(Last, X);
					}
				}
			}
		}
		return Last - First;
	}
}

TEST_CASE("What stands on the ground in the first game does so in the second, wherever that begins in its tiles", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const FFloor Floor = GENERATE(FFloor{0, 32}, FFloor{6, 26}, FFloor{13, 19}, FFloor{26, 6}, FFloor{11, 2});
	CAPTURE(Floor.From, Floor.Rows);
	FHostLevel Level(Game);
	const int32 Top = (Row + 1) * Tile + Floor.From;

	SECTION("whatever it is, but for goodies, which hang where they are put")
	{
		Level.Put(Near, Row, Diamondus, Turtle());
		Level.Put(Near + 1, Row, Diamondus, EventOfKind(Diamondus, Kind::Spring));
		Level.Put(Near + 2, Row, Diamondus, EventOfKind(Diamondus, Kind::Checkpoint));
		Level.Put(Near + 3, Row, Diamondus, EventOfKind(Diamondus, Kind::EndSign));
		Level.Put(Near + 4, Row, Diamondus, EventOfKind(Diamondus, Kind::Item));
		// These hang in the air, too far up for the ground to matter.
		Level.Put(Near + 5, Row - 3, Diamondus, EventOfKind(Diamondus, Kind::Spring));
		Level.Begin();
		Level.ShapeFloor(Floor.From, Floor.Rows);
		Level.Step();
		std::map<int32, int32> Feet = FeetIn(Level);
		REQUIRE(Feet.size() == 6);
		for (int32 X = 0; X < 4; ++X)
		{
			CAPTURE(X);
			CHECK(Feet[Near + X] == Top);
		}
		CHECK(Feet[Near + 4] == (Row + 1) * Tile);
		CHECK(Feet[Near + 5] == (Row - 2) * Tile);
	}

	SECTION("also what is put into the ground")
	{
		Level.Put(Near, Row + 1, Diamondus, Turtle());
		Level.Put(Near + 1, Row + 1, Diamondus, EventOfKind(Diamondus, Kind::Item));
		Level.Begin();
		Level.ShapeFloor(Floor.From, 32 - Floor.From);
		Level.Step();
		std::map<int32, int32> Feet = FeetIn(Level);
		// A floor that fills its tiles has no top that could be seen from the row below.
		const int32 Stands = Floor.From == 0 ? (Row + 2) * Tile : Top;
		CHECK(Feet[Near] == Stands);
		CHECK(Feet[Near + 1] == Stands);
	}

	SECTION("and who walks there walks")
	{
		Level.Put(Near, Row, Diamondus, Turtle());
		Level.Begin();
		Level.ShapeFloor(Floor.From, Floor.Rows);
		CHECK(WayOf(Level, 600) > 3 * Tile);
	}

	SECTION("and turns where the ground ends")
	{
		constexpr int32 Wide = 3;
		Level.Put(Near + 1, Row, Diamondus, Turtle());
		Level.Open(Near - 1, Row + 1);
		Level.Open(Near + Wide, Row + 1);
		Level.Begin();
		Level.ShapeFloor(Floor.From, Floor.Rows);
		const int32 Way = WayOf(Level, 1500);
		CHECK(Way > Tile);
		CHECK(Way < Wide * Tile);
	}

	SECTION("and a bridge hangs between the ground on its sides")
	{
		const int32 Bridge = EventWhere(Diamondus, [](const Jazz1::FEvent& Event) { return Event.Behaviour == Behaviour::Bridge; });
		const int32 Width = EventOf(Diamondus, Bridge).A * EventOf(Diamondus, Bridge).C * Jazz1::PixelsPerColumn / Tile;
		for (int32 X = Near; X < Near + Width; ++X)
		{
			Level.Open(X, Row + 1);
		}
		Level.Put(Near, Row + 1, Diamondus, Bridge);
		Level.Begin();
		Level.ShapeFloor(Floor.From, Floor.Rows);
		int32 Lowest = 0;
		CHECK(Level.StepUntil([&] { Lowest = std::max(Lowest, Level.Y()); return Level.X() > (Near + Width + 1) * Tile; }, Right, 300));
		// It sags, but nobody falls.
		CHECK(Lowest < Top + Tile / 2);
	}
}
