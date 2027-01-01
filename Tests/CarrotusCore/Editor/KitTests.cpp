#include "Editor/EditionStock.h"
#include "Support/PlayerGames.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>

using namespace Carrotus;
using namespace Carrotus::Editor;

namespace
{
	struct FKitted
	{
		std::shared_ptr<const FEditionStock> Stock;
		FDrawing Drawing;
		FKit Kit;
	};

	FKitted KitOf(EEdition Edition, std::string File)
	{
		TResult<std::shared_ptr<const FEditionStock>> Stock = FEditionStock::Open(*Tests::PlayerGames().Find(Edition));
		REQUIRE(Stock);
		Episodes::FLevelHead Head;
		Head.Model = {Edition, std::move(File)};
		Head.bBeginsEmpty = false;
		const TResult<FModelLevel> Model = FModelLevel::Read(Stock.Value()->Folder(), Head);
		REQUIRE(Model);
		TResult<FKit> Kit = Stock.Value()->KitFor(Model.Value());
		REQUIRE(Kit);
		return {Stock.Value(), Model.Value().Draw({}), std::move(Kit.Value())};
	}

	const FThingKind* Named(const FKit& Kit, std::string_view Name)
	{
		const auto Found = std::ranges::find(Kit.Things, Name, &FThingKind::Name);
		return Found != Kit.Things.end() ? &*Found : nullptr;
	}

	/** Everything the level has is something the kit can paint. */
	void CheckCovers(const FKitted& Kitted)
	{
		std::ptrdiff_t Unknown = 0;
		for (const FTileLayer& Layer : Kitted.Drawing.Layers)
		{
			Unknown += std::ranges::count_if(Layer.Tiles, [&](uint32 Tile) { return Kitted.Kit.TileOf(Tile) == nullptr; });
		}
		CHECK(Unknown == 0);
		// Some cells of the second game's levels have numbers that mean nothing.
		constexpr std::array<uint32, 8> Empty{0, 32, 82, 239, 243, 253, 254, 255};
		CHECK(std::ranges::all_of(Kitted.Drawing.Things, [&](uint32 Thing) { return Kitted.Kit.KindOf(Thing) != nullptr || std::ranges::find(Empty, Thing & 0xff) != Empty.end(); }));
		CHECK(std::ranges::is_sorted(Kitted.Kit.Things, {}, &FThingKind::Group));
	}
}

TEST_CASE("What can be said of a thing has its own bits of it", "[Editor]")
{
	const FThingNumber Speed{"Speed", 12, 8, true, {}};
	CHECK(Speed.Least() == -128);
	CHECK(Speed.Most() == 127);
	const uint32 Belt = Speed.Put(0xf0000a0a, -5);
	CHECK(Belt == 0xf00fba0a);
	CHECK(Speed.In(Belt) == -5);
	CHECK(Speed.In(Speed.Put(Belt, 1000)) == 127);
	const FThingNumber There{"There", 8, 2, false, {"Always", "Easy", "Hard"}};
	CHECK(There.Most() == 2);
	CHECK(There.In(There.Put(0, 3)) == 2);
}

TEST_CASE("A kit has the first game's blocks and all that is in the level's table", "[Editor]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const FKitted Kitted = KitOf(EEdition::Jazz1, "level0.000");
	CheckCovers(Kitted);
	CHECK(Kitted.Kit.Painted == 240);
	CHECK(Kitted.Kit.TileOf(0x80ff) == nullptr);
	for (const std::string_view Name : {"Carrot", "End Sign", "Checkpoint Sign", "Spring", "Enemy", "Bridge"})
	{
		INFO(Name);
		const FThingKind* const Kind = Named(Kitted.Kit, Name);
		REQUIRE(Kind != nullptr);
		CHECK(Kind->Picture.IsThere());
	}
	const FThingKind* const Spikes = Named(Kitted.Kit, "Spikes");
	REQUIRE(Spikes != nullptr);
	CHECK_FALSE(Spikes->Picture.IsThere());
	// A sign stands on the ground of its cell.
	const FKitPicture& Sign = Named(Kitted.Kit, "End Sign")->Picture;
	CHECK(Sign.Y + Sign.Height == FKitTile::Size);
	CHECK(Sign.Width > 20);
}

TEST_CASE("The second game's things look the same whenever they are looked at", "[Editor]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FKitted First = KitOf(EEdition::Jazz2, "castle1.j2l");
	const FKitted Second = KitOf(EEdition::Jazz2, "castle1.j2l");
	REQUIRE(First.Kit.Things.size() == Second.Kit.Things.size());
	int32 Seen = 0;
	for (std::size_t Index = 0; Index < First.Kit.Things.size(); ++Index)
	{
		const FKitPicture& One = First.Kit.Things[Index].Picture;
		const FKitPicture& Other = Second.Kit.Things[Index].Picture;
		CAPTURE(First.Kit.Things[Index].Name);
		CHECK((One.X == Other.X && One.Y == Other.Y && One.Width == Other.Width && One.Height == Other.Height));
		CHECK((One.Pixels == Other.Pixels));
		Seen += One.IsThere() ? 1 : 0;
	}
	CHECK(Seen > 150);
}

TEST_CASE("Levels lend each of their things once, in the colours it has at home", "[Editor][Brought]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const TResult<std::shared_ptr<const FEditionStock>> Stock = FEditionStock::Open(*Tests::PlayerGames().Find(EEdition::Jazz1));
	REQUIRE(Stock);
	const std::vector<Episodes::FGameLevel> Levels{{EEdition::Jazz1, "level0.002"}, {EEdition::Jazz1, "level1.002"}, {EEdition::Jazz1, "level0.002"}};
	const std::vector<FThingShelf::FEntry> Entries = Stock.Value()->EntriesOf(Levels);
	const std::vector<FThingShelf::FEntry> OfFirst = Stock.Value()->EntriesOf({Levels.front()});
	CHECK(OfFirst.size() > 20);
	CHECK(Entries.size() >= OfFirst.size());
	CHECK(Entries.size() < OfFirst.size() * 2);
	CHECK(std::ranges::is_sorted(Entries, {}, [](const FThingShelf::FEntry& Entry) { return Entry.Kind->Group; }));
	int32 Enemies = 0;
	for (const FThingShelf::FEntry& Entry : Entries)
	{
		CAPTURE(Entry.Kind->Name, Entry.Source.Number);
		CHECK(Entry.Source.Number == static_cast<int32>(Entry.Kind->Number));
		REQUIRE(Entry.Kind->Colours != nullptr);
		CHECK((*Entry.Kind->Colours == *Entries.front().Kind->Colours));
		// One boss comes with companions and a place of its own.
		CHECK(Entry.Kind->Name != "Boss");
		Enemies += Entry.Kind->Group == EThingGroup::Enemies && Entry.Kind->Picture.IsThere() ? 1 : 0;
	}
	CHECK(Enemies > 2);
	const FThingShelf::FEntry& Any = Entries.back();
	const std::vector<FThingShelf::FEntry> One = Stock.Value()->EntriesOf(Any.Source.Level, {Any.Source.Number});
	REQUIRE(One.size() == 1);
	CHECK(One.front().Kind->Name == Any.Kind->Name);
	CHECK(One.front().Kind->Picture.Pixels == Any.Kind->Picture.Pixels);
	CHECK(Stock.Value()->EntriesOf({EEdition::Jazz1, "level0.099"}, {1}).empty());
}

TEST_CASE("The second game lends levels of the first what is of use there", "[Editor][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const TResult<std::shared_ptr<const FEditionStock>> Stock = FEditionStock::Open(*Tests::PlayerGames().Find(EEdition::Jazz2));
	REQUIRE(Stock);
	const Episodes::FGameLevel Stage{EEdition::Jazz2, "castle1.j2l"};
	const std::vector<FThingShelf::FEntry> Entries = Stock.Value()->EntriesOf({Stage});
	CHECK(Entries.size() > 130);
	CHECK(std::ranges::is_sorted(Entries, {}, [](const FThingShelf::FEntry& Entry) { return Entry.Kind->Group; }));
	const auto Find = [&Entries](std::string_view Name) { return std::ranges::find_if(Entries, [Name](const FThingShelf::FEntry& Entry) { return Entry.Kind->Name == Name; }); };
	for (const FThingShelf::FEntry& Entry : Entries)
	{
		CAPTURE(Entry.Kind->Name);
		CHECK(Entry.IsOfSecondGame());
		CHECK(Entry.Kind->Number == (Episodes::OtherGameMark | static_cast<uint32>(Entry.Source.Number)));
		CHECK((Entry.Kind->Group != EThingGroup::Enemies || Entry.Kind->Picture.IsThere()));
		CHECK((Entry.Kind->Colours != nullptr && *Entry.Kind->Colours == *Entries.front().Kind->Colours));
		REQUIRE_FALSE(Entry.Kind->Numbers.empty());
		CHECK(Entry.Kind->Numbers.front().Most() == 2);
		CHECK(std::ranges::find(Entry.Kind->Numbers, "Lit", &FThingNumber::Name) == Entry.Kind->Numbers.end());
	}
	for (const std::string_view Name : {"H-Pole", "Norm Turtle", "Red Spring", "Birdy", "Gem barrel", "Bridge", "End of Level signpost"})
	{
		INFO(Name);
		CHECK(Find(Name) != Entries.end());
	}
	// What only means something in levels of their own game, and all bosses.
	for (const std::string_view Name : {"Tuf Boss", "Set Light", "Jazz Level Start", "Trigger Scenery", "Text", "Water Level"})
	{
		INFO(Name);
		CHECK(Find(Name) == Entries.end());
	}
	const auto Warp = Find("Warp");
	REQUIRE(Warp != Entries.end());
	CHECK(std::ranges::find(Warp->Kind->Numbers, "ID", &FThingNumber::Name) != Warp->Kind->Numbers.end());
	CHECK(std::ranges::find(Warp->Kind->Numbers, "Coins", &FThingNumber::Name) == Warp->Kind->Numbers.end());

	const std::vector<FThingShelf::FEntry> One = Stock.Value()->EntriesOf(Stage, {117});
	REQUIRE(One.size() == 1);
	CHECK(One.front().Kind->Name == "Norm Turtle");
	CHECK(One.front().Kind->Picture.Pixels == Find("Norm Turtle")->Kind->Picture.Pixels);
	CHECK(Stock.Value()->EntriesOf(Stage, std::vector<int32>()).empty());

	// Nobody has to know what a bridge needs to be one, and nothing is said that cannot be seen.
	const auto Bridge = Find("Bridge");
	REQUIRE(Bridge != Entries.end());
	CHECK(Bridge->Kind->Numbers[1].In(Bridge->Kind->Usual) > 1);
	for (const FThingShelf::FEntry& Entry : Entries)
	{
		uint32 Left = Entry.Kind->Usual;
		std::ranges::for_each(Entry.Kind->Numbers, [&Left](const FThingNumber& Number) { Left = Number.Put(Left, 0); });
		INFO(Entry.Kind->Name);
		CHECK(Left == 0);
	}

	// Whatever is said of one, it is the same thing.
	FKit Kit;
	Kit.Brought = {One.front().Kind, Warp->Kind};
	CHECK(Kit.KindOf(Episodes::OtherGameMark | 230 | 7 << 12 | 1 << 8) == Warp->Kind.get());
	CHECK(Kit.KindOf(230) == nullptr);
}

TEST_CASE("A kit has the second game's tiles and everything its own list names", "[Editor]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const FKitted Kitted = KitOf(EEdition::Jazz2, "castle1.j2l");
	CheckCovers(Kitted);
	const FKit& Kit = Kitted.Kit;
	CHECK(Kit.Painted > 500);
	CHECK(Kit.FirstAnimated < static_cast<int32>(Kit.Tiles.size()));
	CHECK(Kit.NumberOf(Kit.Flipped(17)) == 17);
	CHECK(Kit.IsFlipped(Kit.Flipped(17)));
	// The one who wakes the boss is not to be seen, and one boss has pictures in the Christmas edition alone.
	CHECK(std::ranges::count_if(Kit.Things, [](const FThingKind& Kind) { return Kind.Group == EThingGroup::Enemies && !Kind.Picture.IsThere(); }) == 2);
	const FThingKind* const Ending = Named(Kit, "Area End Of Level");
	REQUIRE(Ending != nullptr);
	CHECK(Ending->Number == 17);
	CHECK(Ending->Group == EThingGroup::Signs);
	CHECK(Ending->Label == std::array<std::string, 2>{"End", "Area"});
	const auto Secret = std::ranges::find(Ending->Numbers, "Secret", &FThingNumber::Name);
	REQUIRE(Secret != Ending->Numbers.end());
	CHECK(Secret->Put(17, 1) == 0x1011);
	CHECK(Kit.KindOf(0x1011) == Ending);
	CHECK(Named(Kit, "EMPTY") == nullptr);
}
