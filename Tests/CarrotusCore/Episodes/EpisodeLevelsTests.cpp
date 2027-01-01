#include "Episodes/FirstLevel.h"
#include "Episodes/SecondLevel.h"
#include "Jazz1/Play/Play.h"
#include "Jazz1/Play/ThingsLeft.h"
#include "Library/Editions.h"
#include "Support/PlayerGames.h"

#include <format>

using namespace Carrotus;
using namespace Carrotus::Episodes;

namespace
{
	/** Through a file and back. */
	FLevelText Again(const FLevelText& Text) { return FLevelText(Text.Write("# A level\n")); }

	void EachFirst(EEdition Edition, const std::function<void(const Jazz1::FLevel&)>& Look)
	{
		CARROTUS_REQUIRE_EDITION(Folder, Edition);
		constexpr int32 Worlds = 1000;
		constexpr int32 MostLevels = 10;
		int32 Count = 0;
		for (int32 World = 0; World < Worlds; ++World)
		{
			for (int32 Number = 0; Number < MostLevels; ++Number)
			{
				const std::string Name = Jazz1::LevelFile(World, Number);
				if (!Folder.Has(Name))
				{
					continue;
				}
				CAPTURE(Name);
				const TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
				REQUIRE(Bytes);
				// Holiday Hare's others are of an older make, which its program cannot read either.
				if (const TResult<Jazz1::FLevel> Level = Jazz1::ReadLevel(Bytes.Value(), Number, World))
				{
					Look(Level.Value());
					++Count;
				}
			}
		}
		CHECK(Count > 0);
	}

	void EachSecond(EEdition Edition, const std::function<void(const Jazz2::FLevelFile&)>& Look)
	{
		CARROTUS_REQUIRE_EDITION(Folder, Edition);
		int32 Count = 0;
		for (const std::string& Name : Folder.Names())
		{
			if (!Name.ends_with(".j2l") && !Name.ends_with(".J2L"))
			{
				continue;
			}
			CAPTURE(Name);
			const TResult<std::vector<uint8>> Bytes = Folder.Read(Name);
			REQUIRE(Bytes);
			const TResult<Jazz2::FLevelFile> Level = Jazz2::ReadLevelFile(Bytes.Value());
			REQUIRE(Level);
			Look(Level.Value());
			++Count;
		}
		CHECK(Count > 0);
	}

	bool AreSame(const Jazz1::FLevel& One, const Jazz1::FLevel& Other)
	{
		return One.Grid == Other.Grid && One.Music == Other.Music && One.StartColumn == Other.StartColumn && One.StartY == Other.StartY && One.WaterY == Other.WaterY;
	}

	bool AreSame(const Jazz2::FLevelFile& One, const Jazz2::FLevelFile& Other)
	{
		bool bAre = One.Events == Other.Events && One.Music == Other.Music && One.StartLight == Other.StartLight && One.LeastLight == Other.LeastLight && One.Help == Other.Help;
		for (std::size_t Index = 0; Index < One.Layers.size(); ++Index)
		{
			const Jazz2::FLayer& Is = One.Layers[Index];
			const Jazz2::FLayer& Was = Other.Layers[Index];
			bAre = bAre && Is.Width == Was.Width && Is.RepeatedWidth == Was.RepeatedWidth && Is.Height == Was.Height && TilesOf(One, Is) == TilesOf(Other, Was);
		}
		return bAre;
	}
}

TEST_CASE("Every level of the first game is the same again when it is built anew on an empty one", "[Episodes][Jazz1]")
{
	const EEdition Edition = GENERATE(EEdition::Jazz1, EEdition::HolidayHare95);
	EachFirst(Edition, [](const Jazz1::FLevel& Level) {
		const Jazz1::FLevel Empty = WithoutCells(Level);
		FLevelText Text;
		PutInto(Text, Level, Empty);
		int32 Unread = 0;
		const Jazz1::FLevel Built = LayOver(Again(Text), Empty, Unread);
		CHECK(Built.Music == Level.Music);
		CHECK(Built.StartColumn == Level.StartColumn);
		CHECK(Built.StartY == Level.StartY);
		CHECK(Built.WaterY == Level.WaterY);
		CHECK(AreSame(Built, Level));
		CHECK(Unread == 0);
	});
}

TEST_CASE("A level of the first game that nobody has changed says nothing", "[Episodes][Jazz1]")
{
	EachFirst(EEdition::Jazz1, [](const Jazz1::FLevel& Level) {
		FLevelText Text;
		PutInto(Text, Level, Level);
		CHECK(Text.Write("").empty());
		int32 Unread = 0;
		const Jazz1::FLevel Same = LayOver(Text, Level, Unread);
		CHECK(AreSame(Same, Level));
		CHECK(Same.Items == Level.Items);
		CHECK(Same.Enemies == Level.Enemies);
	});
}

TEST_CASE("Every level of the second game is the same again when it is built anew on an empty one", "[Episodes][Jazz2]")
{
	const EEdition Edition = GENERATE(EEdition::Jazz2, EEdition::ChristmasChronicles);
	EachSecond(Edition, [](const Jazz2::FLevelFile& Level) {
		const Jazz2::FLevelFile Empty = WithoutCells(Level);
		CHECK(std::ranges::count(Empty.Events, 0u) == static_cast<std::ptrdiff_t>(Empty.Events.size()));
		FLevelText Text;
		PutInto(Text, Level, Empty);
		int32 Unread = 0;
		CHECK(AreSame(LayOver(Again(Text), Empty, Unread), Level));
		CHECK(Unread == 0);
	});
}

TEST_CASE("A level of the second game that nobody has changed says nothing", "[Episodes][Jazz2]")
{
	EachSecond(EEdition::Jazz2, [](const Jazz2::FLevelFile& Level) {
		FLevelText Text;
		PutInto(Text, Level, Level);
		CHECK(Text.Write("").empty());
	});
}

TEST_CASE("A layer of the second game keeps what fits when its size changes", "[Episodes][Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const TResult<Jazz2::FLevelFile> Read = Jazz2::ReadLevelFile(Folder.Read("castle1.j2l").Value());
	REQUIRE(Read);
	const Jazz2::FLevelFile& Level = Read.Value();
	const Jazz2::FLayer& Was = Level.Layers[Jazz2::PlayLayer];
	const std::vector<uint32> Before = TilesOf(Level, Was);
	const int32 Across = Was.GroupsAcross() * 4;

	Jazz2::FLevelFile Changed = Level;
	Resize(Changed, Jazz2::PlayLayer, Was.Width + 9, Was.Height - 5);
	const Jazz2::FLayer& Is = Changed.Layers[Jazz2::PlayLayer];
	const std::vector<uint32> After = TilesOf(Changed, Is);
	const int32 NowAcross = Is.GroupsAcross() * 4;
	REQUIRE(Changed.Events.size() == static_cast<std::size_t>(Is.Width * Is.Height));
	bool bIsKept = true;
	for (int32 Row = 0; Row < Is.Height; ++Row)
	{
		for (int32 Column = 0; Column < Is.Width; ++Column)
		{
			const bool bWasThere = Column < Was.Width;
			const auto WasAt = static_cast<std::size_t>(Row * Across + Column);
			const auto IsAt = static_cast<std::size_t>(Row * NowAcross + Column);
			const uint32 Event = Changed.Events[static_cast<std::size_t>(Row * Is.Width + Column)];
			bIsKept = bIsKept && (Column >= Across || After[IsAt] == Before[WasAt]) && Event == (bWasThere ? Level.Events[static_cast<std::size_t>(Row * Was.Width + Column)] : 0u);
		}
	}
	CHECK(bIsKept);

	FLevelText Text;
	PutInto(Text, Changed, Level);
	int32 Unread = 0;
	CHECK(AreSame(LayOver(Again(Text), Level, Unread), Changed));
	CHECK(Unread == 0);
}

TEST_CASE("Enemies and things are counted as the first game's own files have them", "[Episodes][Jazz1]")
{
	std::string Otherwise;
	EachFirst(EEdition::Jazz1, [&](const Jazz1::FLevel& Level) {
		Jazz1::FLevel Counted = Level;
		CountThings(Counted);
		if (Counted.Items != Level.Items || Counted.Enemies != Level.Enemies)
		{
			Otherwise += std::format("before {} of {}: items {} {}, enemies {} {} {}, {} {} {}\n", Level.NextLevel, Level.NextWorld, Level.Items, Counted.Items, Level.Enemies[0],
				Level.Enemies[1], Level.Enemies[2], Counted.Enemies[0], Counted.Enemies[1], Counted.Enemies[2]);
		}
	});
	INFO(Otherwise);
	// These have some that cannot be reached, or none but the boss is asked for.
	CHECK(std::ranges::count(Otherwise, '\n') == 11);
}
