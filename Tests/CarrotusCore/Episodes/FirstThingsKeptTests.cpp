#include "Foundation/Crc32.h"
#include "Jazz2/Picture/PlayPicture.h"
#include "Jazz2/Shell/SavedLevel.h"
#include "Support/FirstThingKinds.h"

#include <algorithm>
#include <cstring>
#include <utility>

using namespace Carrotus;
using namespace Carrotus::Tests;
using namespace Carrotus::Tests::Lent;

namespace
{
	constexpr int32 Row = FHostLevel::Row;

	/** Where all that matters of a level's things is. */
	std::vector<std::array<int32, 4>> PlacesIn(const Jazz2::FPlayState& State)
	{
		std::vector<std::array<int32, 4>> All;
		for (const Guests::FFirstRegion& Region : State.First.Regions)
		{
			All.push_back({Region.TileX, Region.TileY, static_cast<int32>(Region.Play.RandomSeed), static_cast<int32>(Region.Play.Step)});
			for (std::size_t Index = 0; Index < Region.Play.Objects.size(); ++Index)
			{
				const Jazz1::FObject& Object = Region.Play.Objects[Index];
				Region.Play.ObjectUsed[Index] != 0 ? All.push_back({static_cast<int32>(Index), Object.X, Object.Y, Object.Health}) : void();
			}
		}
		for (const Jazz2::FPlayer& P : State.Players)
		{
			All.push_back({P.X, P.Y, P.Score, P.Health});
		}
		return All;
	}

	#define CARROTUS_REQUIRE_BOTH_GAMES() \
		CARROTUS_REQUIRE_EDITION(Second, EEdition::Jazz2); \
		CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1); \
		const FJazz2Game Game = OpenJazz2(EEdition::Jazz2)
}

TEST_CASE("A level goes on with the first game's things as they were when it was saved", "[Lent][Jazz2][Saves]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	// The second makes it several regions.
	constexpr int32 FarAway = 700;
	FHostLevel Level(Game, {HostKinds[Who]}, 900);
	const std::array Kinds{std::pair(Diamondus, Kind::Item), std::pair(Diamondus, Kind::Bird), std::pair(Diamondus, Kind::Health), std::pair(Diamondus, Kind::Spring),
		std::pair(Diamondus, Kind::Item), std::pair(Medivo, Kind::Platform)};
	for (const int32 Begins : {Near, FarAway})
	{
		for (std::size_t Index = 0; Index < Kinds.size(); ++Index)
		{
			const auto& [Home, Its] = Kinds[Index];
			Level.Put(Begins + 4 * static_cast<int32>(Index), Row, Home, EventOfKind(Home, Its));
			Level.Put(Begins + 4 * static_cast<int32>(Index) + 2, Row, Diamondus, Turtle());
		}
	}
	Level.Begin();
	for (int32 Step = 0; Step < 200; ++Step)
	{
		Level.Step(Shoots(Step));
	}
	Level.Step(Right, 40);
	const Guests::FFirstPlay& Now = Level.State->First;
	REQUIRE(Now.Regions.size() == 2);
	CHECK(Now.Mark != 0);

	Jazz2::FSavedLevel Saved{.Level = "castle1", .Episode = "rescue"};
	Saved.Players = {Jazz2::KeepPlayer(Level.Player())};
	const bool bIsLeft = GENERATE(false, true);
	CAPTURE(bIsLeft);
	(bIsLeft ? Saved.Left : Saved.Play) = std::make_shared<Jazz2::FPlayState>(*Level.State);
	const std::vector<uint8> Bytes = Jazz2::WriteSavedLevel(Saved);
	const TResult<Jazz2::FSavedLevel> Read = Jazz2::ReadSavedLevel(Bytes);
	REQUIRE(Read);
	const std::shared_ptr<const Jazz2::FPlayState> Play = bIsLeft ? Read->Left : Read->Play;
	REQUIRE(Play);
	CHECK((bIsLeft ? Read->Play : Read->Left) == nullptr);
	CHECK((PlacesIn(*Play) == PlacesIn(*Level.State)));
	CHECK(Play->First.Mark == Now.Mark);
	CHECK((Play->First.RowsBelow == Now.RowsBelow));

	const std::unique_ptr<Jazz2::FPlayState> Untouched = std::move(Level.State);
	const auto Goes = [&Level](const Jazz2::FPlayState& From)
	{
		Level.State = std::make_unique<Jazz2::FPlayState>(From);
		std::vector<std::vector<std::array<int32, 4>>> Way;
		for (int32 Step = 0; Step < 300; ++Step)
		{
			Level.Step(Step < 150 ? Shoots(Step) : Right);
			Way.push_back(PlacesIn(*Level.State));
		}
		return Way;
	};
	CHECK((Goes(*Play) == Goes(*Untouched)));

	if (bIsLeft)
	{
		// They come back from a side level, and find things as they left them.
		Level.State = std::make_unique<Jazz2::FPlayState>(*Untouched);
		Jazz2::ReturnToLevel(Level.World, *Level.State, *Play);
		CHECK((PlacesIn(*Level.State) == PlacesIn(*Untouched)));
	}
}

TEST_CASE("Saved games from before the first game's things could be there are read", "[Lent][Jazz2][Saves]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	FHostLevel Level(Game);
	Level.Begin();
	Level.Step(Right, 30);
	Jazz2::FSavedLevel Saved{.Level = "castle1", .Episode = "rescue"};
	Saved.Players = {Jazz2::KeepPlayer(Level.Player())};
	Saved.Play = std::make_shared<Jazz2::FPlayState>(*Level.State);
	Saved.LevelSum = 77;
	Saved.bNameIsMadeUp = true;
	std::vector<uint8> Bytes = Jazz2::WriteSavedLevel(Saved);
	// What came last is what is new: a mark, and for each level theirs, how many regions, those they are to, and how many rows.
	constexpr std::size_t New = sizeof(uint32) + sizeof(uint32) + sizeof(uint32) + sizeof(Guests::FFirstPlay::Visitors) + sizeof(uint32);
	Bytes.resize(Bytes.size() - New);
	constexpr std::size_t AfterSign = 8;
	constexpr std::size_t Contents = AfterSign + 2 * sizeof(uint32);
	constexpr uint32 Before = 4;
	const uint32 Checksum = Crc32(std::span(Bytes).subspan(Contents));
	std::memcpy(Bytes.data() + AfterSign, &Before, sizeof(Before));
	std::memcpy(Bytes.data() + AfterSign + sizeof(Before), &Checksum, sizeof(Checksum));
	const TResult<Jazz2::FSavedLevel> Read = Jazz2::ReadSavedLevel(Bytes);
	REQUIRE(Read);
	CHECK(Read->LevelSum == 77);
	CHECK(Read->bNameIsMadeUp);
	REQUIRE(Read->Play);
	CHECK(Read->Play->Players[0].X == Level.Player().X);
	CHECK(Read->Play->First.Regions.empty());
	CHECK(Read->Play->First.Mark == 0);
}

TEST_CASE("The first game's things are seen in the second's picture, in their own colours", "[Lent][Jazz2][Picture]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	FHostLevel Level(Game);
	Level.Put(Near, Row, Diamondus, Turtle());
	Level.Put(Near + 3, Row, Diamondus, EventOfKind(Diamondus, Kind::Spring));
	Level.Put(Near + 5, Row - 3, Medivo, EventOfKind(Medivo, Kind::Platform));
	Level.Begin();
	const Guests::FFirstThings& Things = *Level.World.Level.Lent;
	Jazz2::FPlayPicture Picture(Level.World, ReadArt(Game));
	Picture.SetAmbientLight(false);
	constexpr int32 Ice = 2;
	const int32 Weapon = GENERATE(0, 2);
	Level.Player().Ammo[static_cast<std::size_t>(Weapon)] = 99;
	Level.Player().Weapon = Weapon;
	std::array<int32, 2> Seen{};
	int32 Flat = 0;
	int32 InIce = 0;
	const auto Look = [&]
	{
		Picture.Step(*Level.State, Level.Output);
		const FFrame& Frame = Picture.Latest();
		for (const FFrameItem& Item : Frame.Items)
		{
			REQUIRE(Item.Ink.Colours < Frame.Colours.size());
			for (std::size_t Home = 0; Home < std::min(Things.Colours.size(), Seen.size()); ++Home)
			{
				if (Frame.Colours[Item.Ink.Colours] == Things.Colours[Home])
				{
					++Seen[Home];
					Flat += Item.Ink.Keep != 0xff ? 1 : 0;
				}
			}
		}
		InIce += static_cast<int32>(std::ranges::count_if(Level.Output.Pictures,
			[](const Jazz2::FPicture& Each) { return (Each.Key & Jazz2::FPicture::OfFirstThings) != 0 && Each.Mode == Jazz2::EDrawMode::Frozen; }));
	};
	for (int32 Step = 0; Step < 30; ++Step)
	{
		Level.Step();
		Look();
	}
	REQUIRE(Things.Colours.size() == 2);
	CHECK(Seen[0] >= 40);
	CHECK(Seen[1] >= 20);
	CHECK(Flat == 0);
	// Who is hit only flashes if they live on.
	std::ranges::for_each(Level.State->First.Regions[0].Play.Objects, [](Jazz1::FObject& Object) { Object.Health = 20; });
	for (int32 Step = 0; Step < 60; ++Step)
	{
		Level.Step(Shoots(Step));
		Look();
	}
	CHECK((Weapon == Ice ? InIce : Flat) > 0);
}
