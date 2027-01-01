#include "Editor/Brush.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Editor;

namespace
{
	constexpr uint32 Rock = 7;
	constexpr uint32 Carrot = 40;

	/** Eight cells across and five down, with nothing in them and one begins at the upper left. */
	FLevelWork SmallLevel()
	{
		FDrawing Drawing;
		Drawing.Layers.push_back({.Width = 8, .Height = 5, .Across = 8, .Tiles = std::vector<uint32>(40)});
		Drawing.Things.resize(40);
		Drawing.Settings.Start = FCell{0, 0};
		return FLevelWork(std::move(Drawing));
	}

	/** Its rows one under another, a digit for each tile. */
	std::string Seen(const FLevelWork& Work)
	{
		std::string Text;
		const FTileLayer& Layer = Work.Drawing().PlayLayer();
		for (int32 Y = 0; Y < Layer.Height; ++Y)
		{
			for (int32 X = 0; X < Layer.Width; ++X)
			{
				Text += static_cast<char>('0' + Layer.At({X, Y}));
			}
			Text += '\n';
		}
		return Text;
	}

	const FBrush TwoByTwo{.Width = 2, .Height = 2, .Tiles = {1, 2, 3, 4}};
}

TEST_CASE("A brush is put down whole, and as often as it takes to cover a box", "[Editor]")
{
	FLevelWork Work = SmallLevel();
	Stamp(Work, 0, TwoByTwo, {1, 0});
	// What would lie outside is left out.
	Stamp(Work, 0, TwoByTwo, {7, 4});
	CHECK(Seen(Work) == "01200000\n03400000\n00000000\n00000000\n00000001\n");
	Cover(Work, 0, TwoByTwo, {3, 1, 5, 3});
	CHECK(Seen(Work) == "01200000\n03412121\n00034343\n00012121\n00000001\n");
	Work.Undo();
	CHECK(Seen(Work) == "01200000\n03400000\n00000000\n00000000\n00000001\n");
	Work.Undo();
	Work.Undo();
	CHECK_FALSE(Work.CanUndo());
	CHECK(Seen(Work) == Seen(SmallLevel()));
}

TEST_CASE("Tiles alike are filled up to where others begin", "[Editor]")
{
	FLevelWork Work = SmallLevel();
	const FBrush Wall{.Tiles = {Rock}};
	Cover(Work, 0, Wall, {4, 0, 1, 4});
	// Round the wall's lower end it goes on, but not through a corner.
	Cover(Work, 0, Wall, {5, 4, 1, 1});
	Pour(Work, 0, TwoByTwo, {1, 1});
	CHECK(Seen(Work) == "43437000\n21217000\n43437000\n21217000\n43434700\n");
	Work.Undo();
	CHECK(Seen(Work) == "00007000\n00007000\n00007000\n00007000\n00000700\n");
	Pour(Work, 0, TwoByTwo, {-1, 9});
	CHECK(Seen(Work) == "00007000\n00007000\n00007000\n00007000\n00000700\n");
}

TEST_CASE("What is cut out of a level takes its things along", "[Editor]")
{
	FLevelWork Work = SmallLevel();
	Stamp(Work, 0, TwoByTwo, {0, 0});
	PutThing(Work, {1, 1}, Carrot);
	const FBrush Cut = FBrush::Cut(Work.Drawing(), 0, {0, 0, 2, 2});
	Clear(Work, 0, {0, 0, 2, 2}, 0, true, true);
	CHECK(ThingIn(Work.Drawing(), {1, 1}) == 0);
	CHECK(Seen(Work) == Seen(SmallLevel()));
	Stamp(Work, 0, Cut, {4, 2});
	CHECK(ThingIn(Work.Drawing(), {5, 3}) == Carrot);
	CHECK(Work.Drawing().PlayLayer().At({4, 2}) == 1);

	SECTION("or only one of both is taken away")
	{
		Clear(Work, 0, {5, 3, 1, 1}, 0, true, false);
		CHECK(ThingIn(Work.Drawing(), {5, 3}) == Carrot);
		Clear(Work, 0, {5, 3, 1, 1}, 0, false, true);
		CHECK(ThingIn(Work.Drawing(), {5, 3}) == 0);
	}
}

TEST_CASE("A level begins in one place, which goes elsewhere but not away", "[Editor]")
{
	FLevelWork Work = SmallLevel();
	CHECK(ThingIn(Work.Drawing(), {0, 0}) == StartThing);
	PutThing(Work, {3, 2}, StartThing);
	CHECK(ThingIn(Work.Drawing(), {0, 0}) == 0);
	CHECK(ThingIn(Work.Drawing(), {3, 2}) == StartThing);
	PutThing(Work, {30, 2}, StartThing);
	PutThing(Work, {3, 2}, 0);
	CHECK(ThingIn(Work.Drawing(), {3, 2}) == StartThing);
	Work.Undo();
	CHECK_FALSE(Work.CanUndo());
	CHECK(ThingIn(Work.Drawing(), {0, 0}) == StartThing);
}

TEST_CASE("A quick stroke leaves no gaps", "[Editor]")
{
	CHECK(CellsBetween({2, 2}, {2, 2}) == std::vector<FCell>{{2, 2}});
	CHECK(CellsBetween({0, 0}, {4, 2}) == std::vector<FCell>{{0, 0}, {1, 1}, {2, 1}, {3, 2}, {4, 2}});
	CHECK(CellsBetween({3, 3}, {3, 1}) == std::vector<FCell>{{3, 3}, {3, 2}, {3, 1}});
	const FBox Box = CellsFromTo({5, 1}, {2, 4});
	CHECK((Box.X == 2 && Box.Y == 1 && Box.Width == 4 && Box.Height == 4));
}
