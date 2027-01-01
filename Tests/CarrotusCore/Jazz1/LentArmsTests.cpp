#include "Guests/OpenSecondHud.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Support/GuestRange.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <set>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz1;
using Tests::FGuestLevel;
using Tests::FGuestRange;

namespace
{
	constexpr uint8 Ice = FirstLentWeapon;
	constexpr uint8 Seeker = FirstLentWeapon + 1;
	constexpr uint8 Pepper = FirstLentWeapon + 2;
	constexpr uint8 Electro = FirstLentWeapon + 3;
	constexpr uint8 FrozenFor = 200;

	void TurnAll(FPlayWorld& World)
	{
		for (int32 Arm = 0; Arm < ArmCount; ++Arm)
		{
			World.Endless.Turn(static_cast<EArm>(Arm));
		}
	}

	/** Somebody at a place with one crawling thing, so many columns ahead. */
	struct FMeeting
	{
		FMeeting(const Tests::FJazz1Game& Game, EHero Hero, EPlayStyle Style, int32 Columns) : Visit(Game, 0, 1, Tests::OpenAny(Hero, Style, EPlayStyle::SecondGame))
		{
			Visit.PutAt(Tests::Flat);
			Visit.StepAlone(PlayKey::Right, 4);
			Visit.StepAlone(0, 600);
			FPlayState& State = *Visit.State;
			State.ObjectUsed.fill(0);
			State.ObjectUsed[0] = 1;
			FObject& Object = Thing();
			Object = {};
			static_cast<FEvent&>(Object) = State.Events[FGuestRange::Crawler];
			Object.Number = FGuestRange::Crawler;
			Object.Direction = -1;
			Object.X = Object.HomeX = static_cast<int16>(State.Player.Column + Columns);
			Object.HomeY = State.Player.Y;
			Object.Y = static_cast<int16>(Object.HomeY + 32 - Visit.World.Value().Level.Animations[Object.AnimationLeft].Height);
			Object.TileX = static_cast<uint8>(Object.X / 8);
			Object.TileY = static_cast<uint8>(Object.Y / 32);
		}

		FObject& Thing() { return Visit.State->Objects[0]; }
		uint8& Frozen() { return Visit.State->ObjectFrozen[0]; }

		/** How many pictures of the thing the latest step shows, and how many of them are in ice. */
		std::pair<int32, int32> Pictures() const
		{
			constexpr int32 PartsOfThing = 32;
			std::pair<int32, int32> Count;
			for (const FPicture& Picture : std::span(Visit.Output->Pictures).first(static_cast<std::size_t>(Visit.Output->PictureCount)))
			{
				if (Picture.Key / PartsOfThing == 1 && Picture.Kind == EPicture::Sprite)
				{
					++Count.first;
					Count.second += Picture.bFrozen ? 1 : 0;
				}
			}
			return Count;
		}

		FGuestLevel Visit;
	};
}

TEST_CASE("Those of the second game's weapons that the first has nothing like fire there for who has them without end", "[Jazz1][Jazz2][Guests][Arms]")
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
			for (const uint8 Weapon : {Ice, Seeker, Pepper, Electro})
			{
				FGuestRange Range(Game, Hero, Style, Weapon, 0);
				CAPTURE(static_cast<int32>(Hero), static_cast<int32>(Style), Weapon);
				TurnAll(Range.Visit.World.Value());
				FImageSheet Sheet;
				Range.Visit.Guest->PutOn(Sheet);
				int32 MostShown = 0;
				bool bWasFrozen = false;
				for (int32 Step = 0; Step < 3 * Cadence + 90; ++Step)
				{
					Range.Step(Step < 3 * Cadence ? PlayKey::Fire : 0, 1, Ahead);
					bWasFrozen = bWasFrozen || Range.Visit.State->ObjectFrozen[FGuestRange::Place] > 100;
					std::vector<FFrameItem> Items;
					Range.Visit.Guest->Show(Items);
					MostShown = std::max(MostShown, static_cast<int32>(Items.size()));
				}
				// Jazz as the first game has him is shown by it alone.
				CHECK(MostShown >= (Hero == EHero::Jazz ? 1 : 2));
				CHECK(bWasFrozen == (Weapon == Ice));
				CHECK((Weapon == Ice ? Range.Taken == 0 : Weapon == Electro ? Range.Taken >= 3 : Range.Taken >= 2));
				CHECK((Weapon != Seeker || Range.Taken <= 8));
				CHECK(Range.Visit.Player().Weapon == Weapon);
				CHECK(Range.Ammo() == 0);
			}
		}
	}
}

TEST_CASE("Keys choose the second game's weapons in the first, and the next one follows the last of its own", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto WeaponsBy = [&Game](EPlayStyle Whose, bool bEndless)
	{
		FGuestRange Range(Game, EHero::Lori, EPlayStyle::SecondGame, 0, 1, Whose);
		if (bEndless)
		{
			TurnAll(Range.Visit.World.Value());
		}
		std::vector<int32> Weapons;
		const auto Press = [&](uint32 Key)
		{
			Range.Visit.StepAlone(static_cast<int32>(Key), 2);
			Range.Visit.StepAlone(0, 4);
			Weapons.push_back(Range.Visit.Player().Weapon);
		};
		for (int32 Key = 0; Key < LentWeapons; ++Key)
		{
			Press(PlayKey::FirstLentWeapon << Key);
		}
		Press(PlayKey::FirstWeapon);
		for (int32 Turn = 0; Turn < 9; ++Turn)
		{
			Press(PlayKey::NextWeapon);
		}
		return Weapons;
	};
	CHECK(WeaponsBy(EPlayStyle::SecondGame, true) == std::vector<int32>{Ice, Seeker, Pepper, Electro, 0, 1, 2, 3, 5, Ice, Seeker, Pepper, Electro, 0});
	CHECK(WeaponsBy(EPlayStyle::FirstGame, true) == std::vector<int32>{0, 0, 0, 0, 0, 1, 2, 3, 5, 0, 1, 2, 3, 5});
	CHECK(WeaponsBy(EPlayStyle::SecondGame, false) == std::vector<int32>(14, 0));
}

TEST_CASE("What is in ice stands still, shakes at last and goes on", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 ShakesFor = 0x1d;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FMeeting Meeting(Game, EHero::Spaz, EPlayStyle::SecondGame, 30);
	Meeting.Visit.Step(0, 60);
	const int32 Before = Meeting.Thing().X;
	Meeting.Visit.Step(0, 60);
	REQUIRE(Meeting.Thing().X != Before);
	Meeting.Frozen() = FrozenFor;
	const FObject InIce = Meeting.Thing();
	for (int32 Step = 0; Step < FrozenFor - ShakesFor - 1; ++Step)
	{
		Meeting.Visit.Step();
		const auto [Shown, Frozen] = Meeting.Pictures();
		REQUIRE((Shown >= 1 && Frozen == Shown));
	}
	int32 InIceStill = 0;
	for (int32 Step = 0; Step <= ShakesFor; ++Step)
	{
		Meeting.Visit.Step();
		REQUIRE(Meeting.Pictures().first >= 1);
		InIceStill += Meeting.Pictures().second != 0 ? 1 : 0;
	}
	CHECK((InIceStill > 3 && InIceStill < ShakesFor - 3));
	CHECK(Meeting.Frozen() == 0);
	CHECK((Meeting.Thing().X == InIce.X && Meeting.Thing().Y == InIce.Y && Meeting.Thing().Health == InIce.Health));
	Meeting.Visit.Step(0, 60);
	CHECK(Meeting.Thing().X != InIce.X);
	CHECK(Meeting.Pictures().second == 0);
}

TEST_CASE("Ice keeps the first game's enemies from doing harm, and makes them brittle", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EPlayStyle Style : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		for (const EHero Hero : Tests::All)
		{
			CAPTURE(static_cast<int32>(Hero), static_cast<int32>(Style));
			const auto IsHurtBy = [&](uint8 Frozen)
			{
				FMeeting Meeting(Game, Hero, Style, 1);
				Meeting.Frozen() = Frozen;
				const int32 Before = Meeting.Visit.Player().Health;
				Meeting.Visit.Step(0, 40);
				return Meeting.Visit.Player().Health < Before;
			};
			CHECK(IsHurtBy(0));
			CHECK_FALSE(IsHurtBy(FrozenFor));
		}
	}

	constexpr uint8 Blaster = 0;
	constexpr int32 Ahead = 16;
	FGuestRange Range(Game, EHero::Spaz, EPlayStyle::SecondGame, Blaster);
	Range.Step(PlayKey::Fire, 1, Ahead);
	Range.Step(0, 90, Ahead);
	CHECK(Range.Taken == 1);
	Range.Visit.State->ObjectFrozen[FGuestRange::Place] = FrozenFor;
	Range.Step(PlayKey::Fire, 1, Ahead);
	Range.Step(0, 90, Ahead);
	CHECK(Range.Taken == 4);
	CHECK(Range.Visit.State->ObjectFrozen[FGuestRange::Place] == 0);

	// No ice holds a boss, but it feels the shot.
	FGuestRange Boss(Game, EHero::Spaz, EPlayStyle::SecondGame, Ice, 0);
	TurnAll(Boss.Visit.World.Value());
	Boss.bBoss = true;
	Boss.Step(PlayKey::Fire, 1, Ahead);
	Boss.Step(0, 90, Ahead);
	CHECK(Boss.Taken >= 1);
	CHECK(Boss.Visit.State->ObjectFrozen[FGuestRange::Place] == 0);

	// The last blow breaks it to pieces, which are shown for a while.
	const auto MostShown = [&Game](uint8 Frozen)
	{
		FMeeting Meeting(Game, EHero::Spaz, EPlayStyle::SecondGame, Ahead);
		Meeting.Thing().Health = 1;
		Meeting.Thing().Behaviour = FGuestRange::StaysThere;
		Meeting.Frozen() = Frozen;
		FImageSheet Sheet;
		Meeting.Visit.Guest->PutOn(Sheet);
		int32 Most = 0;
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Meeting.Visit.Step(Step == 0 ? PlayKey::Fire : 0);
			std::vector<FFrameItem> Items;
			Meeting.Visit.Guest->Show(Items);
			Most = std::max(Most, static_cast<int32>(Items.size()));
		}
		CAPTURE(Frozen);
		CHECK(Meeting.Visit.State->ObjectUsed[0] == 0);
		return Most;
	};
	CHECK(MostShown(FrozenFor) > MostShown(0) + 10);
}

TEST_CASE("All that lives in the first game's levels freezes and thaws, or is hurt by the ice", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr uint8 EnemyKind = 0;
	constexpr uint8 LastThatWakes = 0x79;
	constexpr uint32 EventShift = 8;
	// Where these are is up to the clock, and so ice cannot hold them.
	constexpr int32 InSegments = 7;
	constexpr int32 OnChain = 0x1d;
	constexpr int32 Try = 40;
	constexpr int32 Distances = 5;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const std::shared_ptr<IGuest> Guest = Tests::OpenAny(EHero::Spaz, EPlayStyle::SecondGame, EPlayStyle::SecondGame);
	int32 Froze = 0;
	std::set<int32> Hurt;
	for (int32 World = 0; World <= 52; ++World)
	{
		// The same thing is in several levels of a world.
		std::set<std::array<uint8, 3>> Seen;
		for (int32 Number = 0; Folder.Has("level" + std::to_string(Number) + (World < 10 ? ".00" : ".0") + std::to_string(World)); ++Number)
		{
			FGuestLevel Visit(Game, World, Number, Guest);
			TurnAll(Visit.World.Value());
			const FPlayArt Art = LoadPlayArt(Folder, Visit.World.Value()).Value();
			FPlayPicture Picture(Visit.World.Value(), Art);
			Picture.SetGuest(*Visit.State, Guest.get());
			Picture.Begin(*Visit.State);
			Visit.StepAlone(0, 100);
			const auto Begin = std::make_unique<FPlayState>(*Visit.State);
			std::set<uint8> Numbers;
			for (const uint16 Word : Begin->Grid)
			{
				Numbers.insert(static_cast<uint8>((Word & Tile::EventMask) >> EventShift));
			}
			for (const uint8 Event : Numbers)
			{
				const FEvent& Is = Begin->Events[Event & 0x7fu];
				const std::array<uint8, 3> Same{Is.Behaviour, Is.AnimationLeft, Is.Kind};
				if (Event == 0 || Event > LastThatWakes || Is.Kind != EnemyKind || Is.Health < 1 || !Seen.insert(Same).second)
				{
					continue;
				}
				CAPTURE(World, Number, Event, Is.Behaviour);
				*Visit.State = *Begin;
				FPlayState& State = *Visit.State;
				State.ObjectUsed.fill(0);
				State.ObjectUsed[0] = 1;
				State.Player.Weapon = Ice;
				FObject& Object = State.Objects[0];
				Object = {};
				static_cast<FEvent&>(Object) = Is;
				Object.Health = 100;
				const FAnimation& Looks = Visit.World.Value().Level.Animations[Object.AnimationLeft];
				// Some are unseen, and out of anyone's reach, while they look this way.
				Object.Direction = Looks.FrameCount == 1 && Looks.Sprites[0] == NoSprite ? 1 : -1;
				int32 Tries = 0;
				for (; Tries < 2 * Try * Distances && State.ObjectFrozen[0] == 0 && Object.Health == 100 && State.ObjectUsed[0] != 0; ++Tries)
				{
					// Nearer with every shot, for there may be a wall.
					const int32 Ahead = 20 - 4 * (Tries / Try % Distances);
					const int32 Column = State.Player.Column + (State.Player.bFacesRight ? Ahead : -Ahead);
					const int32 Y = State.Player.Y + Guest->Gun().Y - Looks.Height / 2;
					// First with its home there, then with its home as far off as the path it goes along has it.
					const bool bAtHome = Tries < Try * Distances;
					Object.HomeX = static_cast<int16>(bAtHome ? Column : Object.HomeX + Column - Object.X);
					Object.HomeY = static_cast<int16>(bAtHome ? Y : Object.HomeY + Y - Object.Y);
					Object.X = static_cast<int16>(Column);
					Object.Y = static_cast<int16>(Y);
					Object.TileX = static_cast<uint8>(Object.X / 8);
					Object.TileY = static_cast<uint8>(Object.Y / 32);
					State.Player.SafeTime = 100;
					Visit.Step(Tries % Try == 0 ? PlayKey::Fire : 0);
				}
				if (State.ObjectFrozen[0] == 0)
				{
					CHECK(Object.Health < 100);
					Hurt.insert(Is.Behaviour);
					continue;
				}
				++Froze;
				const FObject InIce = Object;
				int32 Shown = 0;
				while (State.ObjectFrozen[0] > 60)
				{
					Visit.Step();
					Picture.Step(State, *Visit.Output);
					const auto IsInIce = [](const FFrameItem& Item) { return Item.Ink.Colours == ColoursInIce; };
					Shown += std::ranges::any_of(Picture.Latest().Items, IsInIce) ? 1 : 0;
					REQUIRE((Object.X == InIce.X && Object.Y == InIce.Y && Object.Health == InIce.Health));
				}
				CHECK(Shown > 0);
				Visit.Step(0, 200);
			}
		}
	}
	CHECK(Froze > 80);
	CHECK(Hurt == std::set<int32>{InSegments, OnChain});
}

TEST_CASE("Seekers find the first game's enemies wherever they are in sight", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	const auto Taken = [&Game](uint8 Weapon, int32 Above, int32 Columns)
	{
		FGuestRange Range(Game, EHero::Lori, EPlayStyle::SecondGame, Weapon, 0);
		TurnAll(Range.Visit.World.Value());
		Range.Above = Above;
		Range.Step(PlayKey::Fire, 1, Columns);
		Range.Step(0, 300, Columns);
		return Range.Taken;
	};
	CHECK(Taken(Seeker, 70, 30) >= 1);
	CHECK(Taken(Electro, 70, 30) == 0);
}

TEST_CASE("The panel has a window for each of the second game's weapons, and ice its colours", "[Jazz1][Jazz2][Guests][Arms][Hud]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	FMeeting Meeting(Game, EHero::Jazz, EPlayStyle::FirstGame, 20);
	FPlayWorld& World = Meeting.Visit.World.Value();
	TurnAll(World);
	const FPlayArt Art = LoadPlayArt(Folder, World).Value();
	FPlayPicture Picture(World, Art);
	FPlayState& State = *Meeting.Visit.State;
	Picture.SetGuest(State, Meeting.Visit.Guest.get());
	Picture.Begin(State);
	const std::set<uint8> OwnNumbers(Art.Panel.Weapons.begin(), Art.Panel.Weapons.end());
	std::set<int32> Windows;
	for (const uint8 Weapon : {Ice, Seeker, Pepper, Electro})
	{
		CAPTURE(Weapon);
		State.Player.Weapon = Weapon;
		for (int32 Step = 0; Step < 60; ++Step)
		{
			Meeting.Visit.Step();
			Picture.Step(State, *Meeting.Visit.Output);
		}
		const FFrame& Frame = Picture.Latest();
		const auto Window = std::ranges::find_if(Frame.Items, [&](const FFrameItem& Item)
			{ return Item.Layer == PlayLayer::Panel && Item.Kind == EFrameItem::Image && Item.Source.Width == FPanelPictures::WeaponWidth && Item.Source.Height == FPanelPictures::WeaponHeight; });
		REQUIRE(Window != Frame.Items.end());
		Windows.insert(Window->Image);
		const FImageSheet::FPlace& Place = Picture.Sheet().Place(Window->Image);
		for (int32 Pixel = 0; Pixel < Place.Width * Place.Height; ++Pixel)
		{
			REQUIRE(OwnNumbers.contains(Picture.Sheet().At(Place.X + Pixel % Place.Width, Place.Y + Pixel / Place.Width)));
		}
	}
	CHECK(Windows.size() == 4);

	const auto InIce = [&Picture] { return std::ranges::count_if(Picture.Latest().Items, [](const FFrameItem& Item) { return Item.Ink.Colours == ColoursInIce; }); };
	CHECK((InIce() == 0 && Picture.Latest().Colours.size() <= ColoursInIce));
	Meeting.Frozen() = FrozenFor;
	Meeting.Visit.Step();
	Picture.Step(State, *Meeting.Visit.Output);
	CHECK(InIce() >= 1);
	CHECK(Picture.Latest().Colours.size() > ColoursInIce);
}

TEST_CASE("The second game's HUD has a sign for each weapon that is lent to the first", "[Jazz1][Jazz2][Guests][Arms][Hud]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	Guests::FGuestGames Games(*Tests::PlayerGames().Find(EEdition::Jazz2), *Tests::PlayerGames().Find(EEdition::Jazz1));
	const TResult<std::unique_ptr<IPlayHud>> Hud = OpenSecondHud(Games, "", 1);
	REQUIRE(Hud);
	FImageSheet Sheet;
	Hud.Value()->PutOn(Sheet);
	Hud.Value()->Begin();
	const auto ImagesFor = [&Hud](uint8 Weapon)
	{
		FHudContent Now;
		Now.Weapon = Weapon;
		Now.bEndless = true;
		Hud.Value()->Step(Now);
		std::vector<FFrameItem> Items;
		Hud.Value()->Show(640, 480, Items);
		std::set<int32> Images;
		for (const FFrameItem& Item : Items)
		{
			CHECK(Item.Image != FFrameItem::None);
			Images.insert(Item.Image);
		}
		return Images;
	};
	std::set<std::set<int32>> Seen;
	for (const uint8 Weapon : {uint8{0}, Ice, Seeker, Pepper, Electro})
	{
		Seen.insert(ImagesFor(Weapon));
	}
	CHECK(Seen.size() == 5);
}
