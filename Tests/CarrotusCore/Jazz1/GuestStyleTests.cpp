#include "Presentation/ImageSheet.h"
#include "Support/GuestVisit.h"
#include "Support/PlayedKeys.h"
#include "Shell/GameShell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>
#include <set>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::All;
using Tests::Flat;
using Tests::FGuestLevel;
using Tests::SecondHeroes;
using Tests::Invite;
using Tests::OpenAny;

TEST_CASE("In the first game's style everybody goes where Jazz does", "[Jazz1][Jazz2][Guests][Style]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr std::size_t Steps = 2500;
	struct FPlace
	{
		int32 World;
		int32 Number;
	};
	// Ground of all kinds: slopes, ice, water, bridges, tubes, and a boss.
	constexpr FPlace Places[] = {{0, 0}, {0, 1}, {1, 1}, {2, 0}, {4, 1}, {7, 0}, {8, 1}, {10, 0}, {13, 0}, {17, 1}};
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : All)
	{
		const std::shared_ptr<IGuest> Guest = OpenAny(Hero, EPlayStyle::FirstGame);
		FImageSheet Sheet;
		Guest->PutOn(Sheet);
		CHECK(Guest->IsLed());
		for (const FPlace& Place : Places)
		{
			CAPTURE(static_cast<int32>(Hero), Place.World, Place.Number);
			FGuestLevel Jazz(Game, Place.World, Place.Number, nullptr);
			FGuestLevel Visit(Game, Place.World, Place.Number, Guest);
			std::size_t Together = 0;
			int32 SinceBlinked = 0;
			int32 Unseen = 0;
			int32 Struck = 0;
			for (uint16 Keys : Tests::PlayedKeys(static_cast<uint32>(Place.World * 8 + Place.Number + 1), Steps))
			{
				// Shots leave each one's own weapon, and hit other things by that.
				Keys = static_cast<uint16>(Keys & ~PlayKey::Fire);
				Jazz.Step(Keys);
				Visit.Step(Keys);
				const FPlayer& His = Jazz.Player();
				const FPlayer& Theirs = Visit.Player();
				if (His.X != Theirs.X || His.Y != Theirs.Y || His.SpeedX != Theirs.SpeedX || His.SpeedY != Theirs.SpeedY || His.Health != Theirs.Health
					|| Jazz.State->Camera.X != Visit.State->Camera.X || Jazz.State->Camera.Y != Visit.State->Camera.Y || His.Animation != Theirs.Animation)
				{
					break;
				}
				std::vector<FFrameItem> Items;
				Guest->Show(Items);
				// They are back in sight a step after they have blinked for the last time.
				SinceBlinked = Theirs.bHurt || Theirs.BlinkTime > 0 ? 0 : SinceBlinked + 1;
				Unseen += Items.empty() && SinceBlinked > 1 ? 1 : 0;
				Struck += Guest->Strikes() ? 1 : 0;
				++Together;
			}
			CHECK(Together == Steps);
			// The first game shows its own Jazz itself.
			CHECK(Guest->IsSeen() == (Hero != EHero::Jazz));
			CHECK((Unseen == 0) == Guest->IsSeen());
			CHECK(Struck == 0);
		}
	}
}

TEST_CASE("In the first game's style everybody shows what they do", "[Jazz1][Jazz2][Guests][Style]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EHero Hero : SecondHeroes)
	{
		CAPTURE(static_cast<int32>(Hero));
		const std::shared_ptr<IGuest> Guest = OpenAny(Hero, EPlayStyle::FirstGame);
		FImageSheet Sheet;
		Guest->PutOn(Sheet);
		FGuestLevel Visit(Game, 0, 1, Guest);
		Visit.State->Player.X = Flat.X;
		Visit.State->Player.Column = Flat.X / PixelsPerColumn;
		Visit.State->Player.Y = Flat.Y;
		/** The pictures seen in so many steps, the first of them left out, in which they still do what they did before. */
		const auto Seen = [&](int32 Keys, int32 Steps, int32 After = 4)
		{
			std::set<int32> Pictures;
			for (int32 Step = 0; Step < Steps; ++Step)
			{
				Visit.State->ObjectUsed.fill(0);
				Visit.Step(Keys);
				std::vector<FFrameItem> Items;
				Guest->Show(Items);
				REQUIRE_FALSE(Items.empty());
				if (Step >= After)
				{
					Pictures.insert(Items.front().Image);
				}
			}
			return Pictures;
		};
		const auto AreOthers = [](const std::set<int32>& Some, const std::set<int32>& Others)
		{ return std::ranges::none_of(Some, [&Others](int32 Picture) { return Others.contains(Picture); }); };
		Seen(PlayKey::Right, 4);
		Seen(0, 60);
		const std::set<int32> Standing = Seen(0, 40);
		const std::set<int32> Firing = Seen(PlayKey::Fire, 12, 1);
		Seen(0, 100);
		const std::set<int32> Crouching = Seen(PlayKey::Down, 40, 8);
		Seen(0, 30);
		const std::set<int32> Looking = Seen(PlayKey::Up, 40, 10);
		Seen(0, 30);
		const std::set<int32> Rising = Seen(PlayKey::Jump, 12);
		Seen(0, 80);
		const std::set<int32> Walking = Seen(PlayKey::Left, 40, 8);
		CHECK(Standing.size() >= 1);
		CHECK(Walking.size() >= 4);
		CAPTURE(Standing, Firing, Crouching, Looking, Rising, Walking);
		for (const std::set<int32>* const Other : {&Firing, &Crouching, &Looking, &Rising, &Walking})
		{
			CHECK(AreOthers(*Other, Standing));
		}
		CHECK(AreOthers(Crouching, Firing));
		CHECK(AreOthers(Rising, Walking));
		CHECK(AreOthers(Rising, Crouching));

		std::vector<int16> SoundOfStep(IGameShell::SoundRate / 70 * 2);
		Seen(0, 200);
		int32 Loudest = 0;
		for (int32 Step = 0; Step < 100; ++Step)
		{
			Visit.State->ObjectUsed.fill(0);
			Visit.Step(Step % 50 < 20 ? PlayKey::Jump : 0);
			std::ranges::fill(SoundOfStep, int16{0});
			Guest->AddSound(SoundOfStep);
			Loudest = std::max<int32>(Loudest, std::ranges::max(SoundOfStep));
		}
		CHECK(Loudest > 500);
	}
}

TEST_CASE("Jazz takes the second game's moves into his own", "[Jazz1][Jazz2][Guests][Style]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const std::shared_ptr<IGuest> Jazz = OpenAny(EHero::Jazz);
	FImageSheet Sheet;
	Jazz->PutOn(Sheet);
	CHECK_FALSE(Jazz->IsLed());

	SECTION("He goes where the second game's Jazz goes")
	{
		FGuestLevel His(Game, 0, 0, Jazz);
		FGuestLevel Theirs(Game, 0, 0, Invite(EHero::SecondJazz));
		int32 Apart = 0;
		for (const uint16 Keys : Tests::PlayedKeys(5, 1500))
		{
			His.Step(Keys & ~PlayKey::Fire);
			Theirs.Step(Keys & ~PlayKey::Fire);
			Apart += His.Player().X != Theirs.Player().X || His.Player().Y != Theirs.Player().Y ? 1 : 0;
		}
		CHECK(Apart == 0);
	}
	SECTION("He is painted in the colours of the level, or of a character in his stead")
	{
		FGuestLevel Visit(Game, 0, 0, Jazz);
		Visit.Step(0, 150);
		std::vector<FFrameItem> Items;
		Jazz->Show(Items);
		REQUIRE(Items.size() == 1);
		CHECK(Items.front().Ink.Colours == IGuest::HeroColours);
	}
	SECTION("From the ground he flies up as the second game's Jazz does, and strikes with it")
	{
		FGuestLevel Visit(Game, 0, 0, Jazz);
		Visit.Step(0, 150);
		const int32 Ground = Visit.Player().Y;
		Visit.Step(PlayKey::Down, 20);
		int32 Highest = Ground;
		bool bStruck = false;
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Visit.Step(PlayKey::Down | PlayKey::Jump);
			Highest = std::min<int32>(Highest, Visit.Player().Y);
			bStruck = bStruck || Jazz->Strikes();
		}
		CHECK(Ground - Highest > 64);
		CHECK(bStruck);
	}
}
