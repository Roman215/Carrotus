#include "Jazz1/Picture/PlayPicture.h"
#include "Presentation/ImageSheet.h"
#include "Shell/GameShell.h"
#include "Support/GuestRange.h"
#include "Support/PlayedKeys.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::FGuestLevel;

namespace
{
	constexpr uint8 Blaster = 0;
	constexpr uint8 Toaster = 1;
	constexpr uint8 Missile = 2;
	constexpr uint8 Launcher = 3;
	constexpr uint8 Tnt = 5;

	using FRange = Tests::FGuestRange;
}

TEST_CASE("The second game's weapons fire in the first as at home", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	constexpr int32 Ahead = 16;
	constexpr int32 Cadence = 0x24;
	for (const EPlayStyle Style : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		for (const EHero Hero : Tests::All)
		{
			CAPTURE(static_cast<int32>(Hero), static_cast<int32>(Style));
			const auto Fire = [&](uint8 Weapon, int32 Held)
			{
				FRange Range(Game, Hero, Style, Weapon);
				Range.Step(PlayKey::Fire, Held, Ahead);
				Range.Step(0, 90, Ahead);
				CHECK(std::ranges::all_of(Range.Visit.State->Shots, [](const FShot& Shot) { return Shot.Sprite == 0; }));
				return std::pair(Range.Taken, 10 - Range.Ammo());
			};
			CHECK(Fire(Launcher, 0) == std::pair(0, 0));
			// A held key fires again and again, at the second game's pace.
			CHECK(Fire(Blaster, 4 * Cadence).first == 4);
			CHECK(Fire(Launcher, 3 * Cadence) == std::pair(3, 3));
			// Two rockets a press, however long, which fly apart: over low things one of them does, and Jazz's other one into the ground.
			const auto [Struck, Volleys] = Fire(Missile, 3 * Cadence);
			CHECK(Struck <= 4);
			CHECK((Struck >= 2 || Hero == EHero::Jazz));
			CHECK(Volleys == 1);
			const auto [Burnt, Used] = Fire(Toaster, 96);
			CHECK(Burnt >= 12);
			CHECK((Used == 3 || Used == 4));
		}
	}
}

TEST_CASE("Jazz keeps a weapon raised that goes on firing", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FRange Range(Game, EHero::Jazz, EPlayStyle::FirstGame, Toaster);
	const uint8 Before = Range.Visit.Player().Animation;
	Range.Step(PlayKey::Fire, 3, 60);
	const uint8 Firing = Range.Visit.Player().Animation;
	CHECK(Firing != Before);
	for (int32 Step = 0; Step < 100; ++Step)
	{
		Range.Step(PlayKey::Fire, 1, 60);
		REQUIRE(Range.Visit.Player().Animation == Firing);
	}
	Range.Step(0, 12, 60);
	CHECK(Range.Visit.Player().Animation != Firing);
}

TEST_CASE("The second game's weapons open what breaks in the first", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	/** A block of the second level that breaks, and so many tiles ahead of the player that nothing but a shot gets to it. */
	constexpr uint16 Breaks = 0x11;
	constexpr int32 TilesAhead = 3;
	constexpr std::size_t PlaceOfBlock = (Tests::Flat.X / 32 + TilesAhead) * LevelRows + Tests::Flat.Y / 32;
	for (const EHero Hero : Tests::All)
	{
		for (const uint8 Weapon : {Blaster, Toaster, Missile, Launcher, Tnt})
		{
			CAPTURE(static_cast<int32>(Hero), Weapon);
			FGuestLevel Visit(Game, 0, 1, Tests::OpenAny(Hero, EPlayStyle::FirstGame, EPlayStyle::SecondGame));
			const auto IsBreaking = [](uint16 Word) { return (Word & Tile::EventMask) >> 8 == Breaks; };
			auto& Grid = Visit.State->Grid;
			const auto Real = std::ranges::find_if(Grid, IsBreaking);
			REQUIRE(Real != Grid.end());
			Grid[PlaceOfBlock] = *Real;
			Visit.PutAt(Tests::Flat);
			Visit.Step(PlayKey::Right, 4);
			Visit.Step(0, 600);
			REQUIRE(IsBreaking(Grid[PlaceOfBlock]));
			Visit.State->Player.Weapon = Weapon;
			Visit.State->Player.Ammo[Weapon] = 10;
			Visit.Step(PlayKey::Fire, 100);
			Visit.Step(0, 300);
			CHECK_FALSE(IsBreaking(Grid[PlaceOfBlock]));
		}
	}
}

TEST_CASE("TNT of the second game goes off beside something, or in time", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : Tests::All)
	{
		CAPTURE(static_cast<int32>(Hero));
		const auto Taken = [&](int32 Columns, int32 Steps)
		{
			FRange Range(Game, Hero, EPlayStyle::FirstGame, Tnt);
			Range.Step(PlayKey::Fire, 1, Columns);
			CHECK(Range.Ammo() == 9);
			float Felt = 0.0f;
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Range.Step(0, 1, Columns);
				Felt = std::max(Felt, Range.Visit.Output->Blast);
			}
			// It lies at their feet.
			CHECK((Felt > 0.5f) == (Range.Taken > 0 || Steps >= 300));
			return Range.Taken;
		};
		CHECK(Taken(10, 40) >= 4);
		// Too far to set it off, near enough to be struck.
		CHECK(Taken(20, 200) == 0);
		CHECK(Taken(20, 300) >= 1);
		CHECK(Taken(40, 300) == 0);
	}
}

TEST_CASE("Everything the second game's weapons show in the first is there to be shown", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : {EHero::Spaz, EHero::Jazz})
	{
		for (const uint8 Weapon : {Blaster, Toaster, Missile, Launcher, Tnt})
		{
			CAPTURE(static_cast<int32>(Hero), Weapon);
			FRange Range(Game, Hero, EPlayStyle::FirstGame, Weapon);
			FImageSheet Sheet;
			Range.Visit.Guest->PutOn(Sheet);
			std::ptrdiff_t Shining = 0;
			const auto Count = [&]
			{
				std::vector<FFrameItem> Items;
				Range.Visit.Guest->Show(Items);
				Shining = std::ranges::count_if(Items, [](const FFrameItem& Item) { return Item.Ink.Shines != 0; });
				for (const FFrameItem& Item : Items)
				{
					REQUIRE(Item.Source.Width > 0);
					REQUIRE((Item.Kind != EFrameItem::Image || Item.Image != FFrameItem::None));
				}
				return static_cast<int32>(Items.size());
			};
			// Jazz as the first game has him is shown by it alone.
			const int32 Before = Count();
			CHECK(Before == (Hero == EHero::Jazz ? 0 : 1));
			CHECK(Shining == 0);
			Range.Step(PlayKey::Fire, 1, 60);
			int32 Most = 0;
			int32 StepsShown = 0;
			int32 StepsShining = 0;
			for (int32 Step = 0; Step < 400; ++Step)
			{
				Range.Step(0, 1, 60);
				const int32 Now = Count();
				Most = std::max(Most, Now);
				StepsShown += Now > Before ? 1 : 0;
				StepsShining += Shining > 0 ? 1 : 0;
			}
			CHECK(Most > Before);
			CHECK(StepsShown > 20);
			CHECK(StepsShining > 20);
			CHECK(Count() == Before);
		}
	}
}

TEST_CASE("Only the weapons are heard of Jazz as the first game has him", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const uint8 Weapon : {Blaster, Toaster, Missile, Launcher, Tnt})
	{
		CAPTURE(Weapon);
		FRange Range(Game, EHero::Jazz, EPlayStyle::FirstGame, Weapon);
		const auto Loudest = [&Range](int32 Keys, int32 Steps)
		{
			int32 Most = 0;
			std::vector<int16> Sound(IGameShell::SoundRate / 70 * 2);
			for (; Steps > 0; --Steps)
			{
				std::ranges::fill(Sound, int16{0});
				Range.Step(Keys, 1, 60);
				Range.Visit.Guest->AddSound(Sound);
				Most = std::max<int32>(Most, std::ranges::max(Sound));
			}
			return Most;
		};
		CHECK(Loudest(PlayKey::Jump, 100) == 0);
		const int32 AsItFires = Loudest(PlayKey::Fire, 1);
		CHECK(std::max(AsItFires, Loudest(0, 300)) > 500);
	}
}

TEST_CASE("The first game's own weapons are what they were", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	// Jazz goes through a level the same way, whoever carries weapons for him that he does not fire.
	FGuestLevel Jazz(Game, 0, 0, nullptr);
	FGuestLevel Carried(Game, 0, 0, Tests::OpenAny(EHero::Jazz, EPlayStyle::FirstGame, EPlayStyle::SecondGame));
	std::size_t Together = 0;
	const std::vector<uint16> Keys = Tests::PlayedKeys(5, 2500);
	for (const uint16 Each : Keys)
	{
		Jazz.Step(Each & ~PlayKey::Fire);
		Carried.Step(Each & ~PlayKey::Fire);
		if (Jazz.Player().X != Carried.Player().X || Jazz.Player().Y != Carried.Player().Y || Jazz.Player().Score != Carried.Player().Score)
		{
			break;
		}
		++Together;
	}
	CHECK(Together == Keys.size());
}
