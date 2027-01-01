#include "Editor/LevelWork.h"
#include "Editor/ModelLevel.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

using namespace Carrotus;
using namespace Carrotus::Editor;

namespace
{
	bool AreSame(const FDrawing& First, const FDrawing& Second)
	{
		const bool bSameLayers = std::ranges::equal(First.Layers, Second.Layers, [](const FTileLayer& A, const FTileLayer& B)
			{ return A.Width == B.Width && A.Height == B.Height && A.Across == B.Across && A.Tiles == B.Tiles; });
		return bSameLayers && First.Things == Second.Things && First.Settings == Second.Settings;
	}

	Episodes::FLevelHead HeadOf(EEdition Edition, std::string File, bool bBeginsEmpty)
	{
		Episodes::FLevelHead Head;
		Head.Model = {Edition, std::move(File)};
		Head.bBeginsEmpty = bBeginsEmpty;
		return Head;
	}

	/** A small level of nothing, with a second layer that goes on beside itself. */
	FDrawing SmallDrawing()
	{
		FDrawing Drawing;
		Drawing.Layers.resize(3);
		Drawing.Layers[0] = {.Width = 6, .Height = 4, .Across = 8, .Tiles = std::vector<uint32>(32)};
		Drawing.Layers[1] = {.Width = 3, .Height = 2, .Across = 12, .Tiles = std::vector<uint32>(24), .bRepeatsX = true};
		Drawing.Things.resize(24);
		return Drawing;
	}

	void CheckAllLevels(const FGameFolder& Folder, EEdition Edition, std::string_view Ending)
	{
		int32 Levels = 0;
		for (const std::string& File : Folder.Names())
		{
			if (Ending.empty() ? !File.starts_with("level") : !File.ends_with(Ending))
			{
				continue;
			}
			INFO(File);
			const Episodes::FLevelHead Head = HeadOf(Edition, File, false);
			const TResult<FModelLevel> Model = FModelLevel::Read(Folder, Head);
			if (!Model)
			{
				continue;
			}
			++Levels;
			Episodes::FLevelText Text;
			Episodes::WriteHead(Head, Text);
			const FDrawing Whole = Model.Value().Draw(Text);
			// As it is, nothing is to be said of it.
			Episodes::FLevelText Unchanged = Text;
			Model.Value().Write(Whole, Unchanged);
			CHECK((Unchanged.Write("") == Text.Write("")));
			// On an empty one, all of it is, and comes back.
			const Episodes::FLevelHead Empty = HeadOf(Edition, File, true);
			const TResult<FModelLevel> Bare = FModelLevel::Read(Folder, Empty);
			REQUIRE(Bare);
			FDrawing Moved = Whole;
			Moved.Settings.Head = Empty;
			Episodes::FLevelText Written;
			Bare.Value().Write(Moved, Written);
			CHECK(AreSame(Bare.Value().Draw(Episodes::FLevelText(Written.Write(""))), Moved));
		}
		CHECK(Levels > 4);
	}
}

TEST_CASE("A level is the same after it has gone through the editor", "[Editor]")
{
	SECTION("in the first game")
	{
		CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
		CheckAllLevels(Folder, EEdition::Jazz1, {});
	}
	SECTION("in its short edition")
	{
		CARROTUS_REQUIRE_EDITION(Folder, EEdition::HolidayHare95);
		CheckAllLevels(Folder, EEdition::HolidayHare95, {});
	}
	SECTION("in the second game")
	{
		CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
		CheckAllLevels(Folder, EEdition::Jazz2, ".j2l");
	}
}

TEST_CASE("What was done to a level can be undone and done again", "[Editor]")
{
	FLevelWork Work(SmallDrawing());
	const FDrawing Before = Work.Drawing();
	CHECK_FALSE(Work.CanUndo());
	CHECK_FALSE(Work.IsChanged());

	Work.Open();
	Work.SetTile(0, {1, 1}, 7);
	Work.SetTile(0, {2, 1}, 8);
	Work.SetTile(0, {1, 1}, 9);
	Work.Close();
	Work.SetThing({5, 3}, 44);
	FLevelSettings Named = Work.Drawing().Settings;
	Named.Head.Name = "Cellar";
	Work.SetSettings(Named);
	Work.Resize(0, 10, 3);
	const FDrawing After = Work.Drawing();
	CHECK(After.Layers[0].At({1, 1}) == 9);
	CHECK(After.Layers[0].At({9, 2}) == 0);
	CHECK(After.ThingAt({5, 3}) == 0);
	CHECK(Work.IsChanged());

	Work.Undo();
	CHECK(Work.Drawing().ThingAt({5, 3}) == 44);
	Work.Undo();
	CHECK(Work.Drawing().Settings.Head.Name.empty());
	Work.Undo();
	CHECK(Work.Drawing().ThingAt({5, 3}) == 0);
	CHECK(Work.Drawing().Layers[0].At({2, 1}) == 8);
	Work.Undo();
	CHECK(AreSame(Work.Drawing(), Before));
	CHECK_FALSE(Work.CanUndo());
	CHECK_FALSE(Work.IsChanged());
	for (int32 Step = 0; Step < 4; ++Step)
	{
		Work.Redo();
	}
	CHECK(AreSame(Work.Drawing(), After));
	CHECK_FALSE(Work.CanRedo());

	// Something else done from here on: what was kept can't be come back to.
	Work.SetKept();
	CHECK_FALSE(Work.IsChanged());
	Work.Undo();
	CHECK(Work.IsChanged());
	Work.SetThing({0, 0}, 1);
	CHECK_FALSE(Work.CanRedo());
	CHECK(Work.IsChanged());
}

TEST_CASE("A level knows what it has had, so that a number from elsewhere is not given away while a way back leads to it", "[Editor][Brought]")
{
	FLevelWork Work(SmallDrawing());
	Work.SetSource(128, {{EEdition::Jazz1, "level0.002"}, 7});
	CHECK_FALSE(Work.IsChanged());
	CHECK_FALSE(Work.HasHad(128));
	Work.SetThing({2, 2}, 128);
	CHECK(Work.HasHad(128));
	Work.SetThing({2, 2}, 0);
	CHECK(Work.HasHad(128));
	Work.Undo();
	Work.Undo();
	CHECK(Work.HasHad(128));
	Work.SetThing({1, 1}, 5);
	CHECK_FALSE(Work.HasHad(128));
	CHECK(Work.Drawing().Sources.at(128).Number == 7);
	// One of the second game's is told by its kind, whatever its word says of it.
	constexpr uint32 Turtle = Episodes::OtherGameMark | 117;
	Work.SetThing({1, 1}, Turtle | 1 << 8);
	CHECK(Work.HasHad(Turtle));
	CHECK_FALSE(Work.HasHad(Episodes::OtherGameMark | 118));
}

TEST_CASE("What a level was brought is written with where it is from, and only what it has", "[Editor][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const Episodes::FLevelHead Head = HeadOf(EEdition::Jazz1, "level0.000", false);
	const TResult<FModelLevel> Model = FModelLevel::Read(Folder, Head);
	REQUIRE(Model);
	FDrawing Drawing = Model.Value().Draw({});
	Drawing.Things[Drawing.ThingPlace({40, 9})] = 200;
	Drawing.Things[Drawing.ThingPlace({0, 0})] = 128;
	Drawing.Things[Drawing.ThingPlace({3, 5})] = Episodes::OtherGameMark | 153 | 4 << 12;
	Drawing.Things[Drawing.ThingPlace({9, 5})] = Episodes::OtherGameMark | 117 | 2 << 8;
	Drawing.Sources = {{128, {{EEdition::Jazz1, "level0.002"}, 7}}, {130, {{EEdition::Jazz1, "level0.002"}, 8}}, {200, {{EEdition::HolidayHare95, "level0.050"}, 9}}};
	Episodes::FLevelText Text;
	Model.Value().Write(Drawing, Text);
	const FDrawing Again = Model.Value().Draw(Episodes::FLevelText(Text.Write("")));
	CHECK(AreSame(Again, Drawing));
	Drawing.Sources.erase(130);
	CHECK(Again.Sources == Drawing.Sources);
}

TEST_CASE("What a level of the second game has from the first is written with where it is from", "[Editor][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Episodes::FLevelHead Head = HeadOf(EEdition::Jazz2, "castle1.j2l", false);
	const TResult<FModelLevel> Model = FModelLevel::Read(Folder, Head);
	REQUIRE(Model);
	FDrawing Drawing = Model.Value().Draw({});
	Drawing.Things[Drawing.ThingPlace({40, 9})] = Episodes::CellOfSource(200, EGame::Jazz2);
	Drawing.Things[Drawing.ThingPlace({0, 0})] = Episodes::CellOfSource(128, EGame::Jazz2);
	// One of its own that has the number of a source.
	Drawing.Things[Drawing.ThingPlace({3, 5})] = 153;
	const Episodes::FThingSource Any{{EEdition::Jazz1, "level0.002"}, 7};
	Drawing.Sources = {{128, Any}, {153, Any}, {200, {{EEdition::HolidayHare95, "level0.050"}, 9}}};
	Episodes::FLevelText Text;
	Model.Value().Write(Drawing, Text);
	const FDrawing Again = Model.Value().Draw(Episodes::FLevelText(Text.Write("")));
	CHECK(AreSame(Again, Drawing));
	Drawing.Sources.erase(153);
	CHECK(Again.Sources == Drawing.Sources);
}

TEST_CASE("Nothing happens where nothing changes, and beyond a layer's edges", "[Editor]")
{
	FLevelWork Work(SmallDrawing());
	const uint32 Version = Work.Version();
	Work.SetTile(0, {0, 0}, 0);
	Work.SetTile(0, {6, 0}, 3);
	Work.SetTile(0, {-1, 0}, 3);
	Work.SetTile(2, {0, 0}, 3);
	Work.SetThing({0, 4}, 3);
	Work.SetSettings(Work.Drawing().Settings);
	Work.Resize(0, 6, 4);
	CHECK_FALSE(Work.CanUndo());
	CHECK(Work.Version() == Version);
	Work.Resize(2, 5, 5);
	Work.SetTile(2, {4, 4}, 3);
	CHECK(Work.Drawing().Layers[2].At({4, 4}) == 3);
}

TEST_CASE("A layer that goes on beside itself has a tile in each of its copies", "[Editor]")
{
	FLevelWork Work(SmallDrawing());
	Work.SetTile(1, {2, 1}, 5);
	const std::vector<uint32>& Tiles = Work.Drawing().Layers[1].Tiles;
	for (const std::size_t Column : {2u, 5u, 8u, 11u})
	{
		CHECK(Tiles[12 + Column] == 5);
	}
	Work.Undo();
	CHECK(std::ranges::count(Tiles, 0u) == 24);
}
