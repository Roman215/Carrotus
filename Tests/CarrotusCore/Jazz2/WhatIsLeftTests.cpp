#include "Jazz2/Formats/EpisodeFile.h"
#include "Support/GuidedLevel.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz2;
using namespace Carrotus::Tests::Guided;

namespace
{
	constexpr uint32 SilverCoin = 0x2c;
	constexpr uint32 GoldCoin = 0x2d;
	constexpr uint32 AmmoCrate = 0x2e;
	constexpr uint32 RedGem = 0x3f;
	constexpr uint32 GemCrate = 0x46;
	constexpr uint32 Carrot = 0x48;
	constexpr uint32 SuperRedGem = 0x43;
	constexpr uint32 SpringCrate = 0x3e;
	constexpr uint32 Turtle = 0x75;
	constexpr uint32 GemRing = 0xc0;
	constexpr uint32 Devan = 0xc9;
	constexpr uint32 Robot = 0xca;
	constexpr uint32 Bees = 0xe1;
	constexpr uint32 Butterfly = 0xec;
	constexpr uint32 BeeBoy = 0xed;
	/** How many things a crate holds, beside which. */
	constexpr int32 CountShift = EventWord::ParameterShift + 8;

	std::ptrdiff_t PlaceOf(const FPlayState& State, uint32 Number) { return std::ranges::find(State.Objects, static_cast<int32>(Number), [](const FObject& O) { return static_cast<int32>(O.Number); }) - State.Objects.begin(); }

	/** All levels that one comes to alone, one after another. */
	std::set<std::string> LevelsOfEpisodes(const FGameFolder& Folder)
	{
		std::set<std::string> Names;
		const auto Follow = [&](std::string Name) {
			while (true)
			{
				std::ranges::transform(Name, Name.begin(), [](char Letter) { return Letter >= 'A' && Letter <= 'Z' ? static_cast<char>(Letter + 'a' - 'A') : Letter; });
				Name = Name.substr(0, Name.find('.'));
				const TResult<std::vector<uint8>> Bytes = Folder.Read(Name + ".j2l");
				if (!Bytes || !Names.insert(Name).second)
				{
					return;
				}
				const TResult<FLevelFile> Level = ReadLevelFile(Bytes.Value());
				REQUIRE(Level);
				Name = Level->NextLevel;
			}
		};
		for (const std::string& File : Folder.Names(".j2e"))
		{
			const TResult<std::vector<uint8>> Bytes = Folder.Read(File);
			REQUIRE(Bytes);
			const TResult<FEpisodeFile> Episode = ReadEpisodeFile(Bytes.Value());
			REQUIRE(Episode);
			Follow(Episode->FirstLevel);
		}
		return Names;
	}
}

TEST_CASE("Enemies, coins, gems and crates with some are left in a level of the second game, asleep or awake", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const int32 Begins = GENERATE(6, 100);
	CAPTURE(Begins);
	constexpr uint32 GemNamed = RedGem << EventWord::ParameterShift;
	constexpr uint32 CarrotInside = Carrot << EventWord::ParameterShift | 1u << CountShift;
	FGuidedLevel Level(WithOnly({SilverCoin, Carrot, GoldCoin, AmmoCrate, RedGem, AmmoCrate | GemNamed | 2u << CountShift, GemCrate, AmmoCrate | CarrotInside, Turtle, AmmoCrate | GemNamed, Bees, Butterfly}, Begins));
	const std::vector<FThingLeft> Left = Level.Left();
	CHECK(CountOf(Left, EKind::Item) == 5);
	CHECK(CountOf(Left, EKind::Enemy) == 1);
	CHECK(Left.size() == 6);
	constexpr int32 AwakeUpTo = 24;
	for (const FThingLeft& Thing : Left)
	{
		CHECK((Thing.Object != 0) == (Begins < AwakeUpTo));
		CHECK(Thing.Place.X / TileSize == Thing.From % Level.World.TileColumns());
	}
}

TEST_CASE("Every level that one plays alone in the second game is left by a way out or by its boss, which comes last", "[Jazz2]")
{
	const EEdition Edition = GENERATE(EEdition::Jazz2, EEdition::ChristmasChronicles);
	CARROTUS_REQUIRE_EDITION(Folder, Edition);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(Edition);
	const std::set<std::string> Names = LevelsOfEpisodes(Game.Folder);
	CHECK(Names.size() >= 3);
	for (const std::string& Name : Names)
	{
		CAPTURE(Name);
		const FPlayWorld World = Tests::LoadLevel(Game, Name);
		FWhatIsLeft Level(World);
		const auto State = std::make_unique<FPlayState>();
		State->Events = World.Level.Events;
		State->ObjectEnd = 1;
		std::vector<FThingLeft> Left;
		Level.Find(*State, FGuideWishes::Everything(), Left);
		CHECK(CountOf(Left, EKind::Item) > 0);
		CHECK(CountOf(Left, EKind::Boss) == 0);
		CHECK(CountOf(Left, EKind::Exit) == 0);
		TakeAll(*State, Left);
		Level.Find(*State, FGuideWishes::Everything(), Left);
		const bool bHasBoss = CountOf(Left, EKind::Boss) != 0;
		if (bHasBoss)
		{
			CHECK(CountOf(Left, EKind::Boss) == std::ssize(Left));
			TakeAll(*State, Left);
			Level.Find(*State, FGuideWishes::Everything(), Left);
		}
		CHECK((bHasBoss || !Left.empty()));
		CHECK(CountOf(Left, EKind::Exit) == std::ssize(Left));
		CHECK(Left.size() <= 4);
	}
}

TEST_CASE("What breaks in a level that several play is not looked for again when it is there anew", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	constexpr uint32 SpringAndGems = SpringCrate | RedGem << EventWord::ParameterShift | 2u << CountShift;
	const FPlayWorld World = Tests::LoadLevel(Game, "castle1", EGameMode::Cooperative, 1, 2, WithOnly({SuperRedGem, 0, SpringAndGems}, 8));
	FWhatIsLeft Level(World);
	const auto State = std::make_unique<FPlayState>();
	BeginLevel(World, *State, std::array{FEntrant{}, FEntrant{}});
	std::vector<FThingLeft> Left;
	Level.Find(*State, FGuideWishes::Everything(), Left);
	REQUIRE(CountOf(Left, EKind::Item) == 1);
	const FThingLeft Gem = Left[0];
	FObject& O = State->Objects[static_cast<std::size_t>(Gem.Object)];
	const auto PutToSleep = [&] {
		O = {};
		State->Events[static_cast<std::size_t>(Gem.From)] &= ~EventWord::Awake;
		Level.Find(*State, FGuideWishes::Everything(), Left);
	};
	const bool bBreaks = GENERATE(false, true);
	CAPTURE(bBreaks);
	if (bBreaks)
	{
		O.Class = ObjectClass::Broken;
		Level.Find(*State, FGuideWishes::Everything(), Left);
		CHECK(CountOf(Left, EKind::Item) == 0);
	}
	PutToSleep();
	CHECK(CountOf(Left, EKind::Item) == (bBreaks ? 0 : 1));
}

TEST_CASE("A swarm in the second game is left as long as one of its bees is", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level(WithOnly({BeeBoy}, 14));
	CHECK(CountOf(Level.Left(), EKind::Enemy) == 1);
	Level.Step({}, 3);
	for (std::ptrdiff_t Flying = 5; Flying > 0; --Flying)
	{
		const std::vector<FThingLeft> Left = Level.Left();
		REQUIRE(CountOf(Left, EKind::Enemy) == Flying);
		Level.State->Objects[static_cast<std::size_t>(Left[0].Object)] = {};
	}
	CHECK(CountOf(Level.Left(), EKind::Enemy) == 0);
}

TEST_CASE("A ring of gems in the ice is still to be had", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level(WithOnly({GemRing}, 14));
	Level.Step({}, 3);
	REQUIRE(CountOf(Level.Left(), EKind::Item) == 1);
	FObject& Ring = Level.State->Objects[static_cast<std::size_t>(PlaceOf(*Level.State, GemRing))];
	Ring.State = ObjectState::Frozen;
	CHECK(CountOf(Level.Left(), EKind::Item) == 1);
	Ring.State = ObjectState::Walks + 1;
	CHECK(CountOf(Level.Left(), EKind::Item) == 0);
}

TEST_CASE("Who fights by a machine is not pointed to as long as that is there", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level(WithOnly({}, 0));
	constexpr int32 AtDevan = 5;
	constexpr int32 AtRobot = 6;
	FPlayState& State = *Level.State;
	State.Objects[AtDevan] = Level.World.Templates[Devan];
	State.Objects[AtDevan].Maker = ObjectMaker::Level;
	State.Objects[AtRobot] = Level.World.Templates[Robot];
	State.Objects[AtRobot].Maker = AtDevan;
	State.ObjectEnd = AtRobot + 1;
	REQUIRE(Level.Left().size() == 1);
	CHECK(Level.Left()[0].Object == AtRobot);
	State.Objects[AtRobot] = {};
	REQUIRE(Level.Left().size() == 1);
	CHECK(Level.Left()[0].Object == AtDevan);
}

TEST_CASE("What somebody has taken in the second game is left no more, and the rest goes on being", "[Jazz2]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	FGuidedLevel Level;
	std::set<int32> Before;
	for (const FThingLeft& Thing : Level.Left())
	{
		Before.insert(Thing.From);
	}
	const std::size_t AtFirst = Before.size();
	std::map<uint32, int32> Gone;
	for (const FPlayerInput& Held : Tests::HeldKeys(3, 6000))
	{
		Level.Step(Held);
		std::set<int32> Now;
		for (const FThingLeft& Thing : Level.Left())
		{
			// What falls out of crates comes besides.
			if (Thing.From >= 0)
			{
				REQUIRE(Before.contains(Thing.From));
				REQUIRE(Now.insert(Thing.From).second);
			}
		}
		for (const int32 Cell : Before)
		{
			Gone[Now.contains(Cell) ? 0u : Level.World.Level.Events[static_cast<std::size_t>(Cell)] & EventWord::NumberMask] += Now.contains(Cell) ? 0 : 1;
		}
		Before = std::move(Now);
	}
	CHECK(Before.size() < AtFirst);
	CHECK(Gone[Turtle] > 0);
	CHECK(Gone[SilverCoin] + 5 * Gone[GoldCoin] == Level.State->Players[0].Coins);
}
