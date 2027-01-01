#include "Episodes/LevelBuild.h"
#include "Episodes/ThingSource.h"
#include "Guests/LentThings.h"
#include "Jazz1/Picture/PlayPicture.h"
#include "Support/AnnexVisit.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <random>

using namespace Carrotus;
using namespace Carrotus::Tests;
namespace Key = Jazz1::PlayKey;

namespace
{
	constexpr int32 Tile = FAnnexLevel::TileSize;
	constexpr int32 Row = FAnnexLevel::Row;
	/** A few steps away from where they begin. */
	constexpr int32 Near = FAnnexLevel::Column + 5;
	constexpr int32 HealthOfHeart = 8;

	/** As the second game numbers them. */
	namespace Thing
	{
		constexpr uint32 Hurts = 2;
		constexpr uint32 UprightPole = 6;
		constexpr uint32 LevelEnds = 17;
		constexpr uint32 FloatUp = 20;
		constexpr uint32 IceAmmo = 33;
		constexpr uint32 GunCrate = 46;
		constexpr uint32 GemBarrel = 49;
		constexpr uint32 RedGem = 63;
		constexpr uint32 Cage = 68;
		constexpr uint32 Carrot = 72;
		constexpr uint32 FireShield = 74;
		constexpr uint32 ExtraLife = 80;
		constexpr uint32 EndSign = 81;
		constexpr uint32 SaveSign = 83;
		constexpr uint32 RedSpring = 85;
		constexpr uint32 SideSpring = 91;
		constexpr uint32 Turtle = 117;
		constexpr uint32 Bridge = 153;
		constexpr uint32 Tube = 206;
		constexpr uint32 Warp = 230;
		constexpr uint32 WarpTarget = 240;
	}
	constexpr uint32 With(uint32 Number, uint32 Parameters) { return Number | Parameters << 12; }

	/** Fires again and again, to the right from the first step on. */
	int32 Shoots(int32 Step) { return Step < 3 ? int32{Key::Right} : Step % 12 < 3 ? int32{Key::Fire} : 0; }

	void PlayWith(FAnnexLevel& Level, int32 (*Keys)(int32), int32 Steps)
	{
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Level.Step(Keys(Step));
		}
	}

	#define CARROTUS_REQUIRE_BOTH_GAMES() \
		CARROTUS_REQUIRE_EDITION(Second, EEdition::Jazz2); \
		CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1); \
		const FJazz1Game Game = OpenJazz1(EEdition::Jazz1)
}

TEST_CASE("A level's cells name things of the second game, of which it takes what fits", "[Episodes][Lent]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	const std::string_view Lines = "from = \"jazz1/level0.000\"\nbegins = \"empty\"\n[events]\n5: @46:12a @117~2 @101 @230:103 @230:3 7 @999\n";
	const Episodes::FLevelText Text(std::span(reinterpret_cast<const uint8*>(Lines.data()), Lines.size()));
	const TResult<Episodes::FFirstBuild> Build = Episodes::BuildFirst(Folder, Text);
	REQUIRE(Build);
	const Jazz1::FLevel& Level = Build.Value().Level;
	REQUIRE(Level.Lent != nullptr);
	const auto At = [&Level](std::size_t X) { return (*Level.Lent)[std::size_t{5} * Jazz1::LevelColumns + X]; };
	CHECK(At(0) == With(Thing::GunCrate, 0x12a));
	CHECK(At(1) == (Thing::Turtle | 2 << 8));
	// A boss, a warp that costs coins, and what is no thing at all.
	CHECK(At(2) == 0);
	CHECK(At(3) == 0);
	CHECK(At(4) == With(Thing::Warp, 3));
	CHECK(At(5) == 0);
	CHECK(At(6) == 0);
	CHECK(Build.Value().Unread == 3);
	CHECK((Level.Grid[std::size_t{5} * Jazz1::LevelRows + 5] & Jazz1::Tile::EventMask) == 7 << 8);

	// All others, in any level, are none that a word can name.
	CHECK_FALSE(Guests::CanBeLent(29));
	CHECK_FALSE(Guests::CanBeLent(216));
	CHECK_FALSE(Guests::CanBeLent(0));
}

TEST_CASE("What moves players in the second game moves them in the first", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	CAPTURE(Kind);
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});

	SECTION("a pole they swing around")
	{
		Level.Put(Near, Row, Thing::UprightPole);
		Level.Begin();
		CHECK(Level.StepUntil([&] { return Level.Things()->Players[0].HPoleTime > 0; }, Key::Right, 60));
		const int32 AtPole = Level.Player().X;
		Level.Step(Key::Right, 30);
		CHECK(std::abs(Level.Player().X - AtPole) < Tile);
		CHECK(Level.StepUntil([&] { return Level.Player().X > (Near + 4) * Tile; }, Key::Right, 200));
	}

	SECTION("springs")
	{
		const auto [Word, bIsUpright] = GENERATE(std::pair(Thing::RedSpring, true), std::pair(Thing::SideSpring, false));
		CAPTURE(Word);
		Level.Put(Near, Row, Word);
		Level.Begin();
		const int32 Floor = Level.Player().Y;
		if (bIsUpright)
		{
			// Whoever runs meets it whichever foot is up.
			Level.Step(0, GENERATE(0, 5, 11, 17, 23));
			CHECK(Level.StepUntil([&] { return Level.Player().Y < Floor - 5 * Tile; }, Key::Right, 120));
			return;
		}
		REQUIRE(Level.StepUntil([&] { return Level.Player().X > (Near - 1) * Tile; }, Key::Right, 80));
		Level.Step(0, 40);
		CHECK(Level.Player().X > (Near + 5) * Tile);
	}

	SECTION("air that carries them")
	{
		for (int32 Up = 0; Up < 8; ++Up)
		{
			Level.Put(FAnnexLevel::Column, Row - Up, Thing::FloatUp);
		}
		Level.Begin();
		const int32 Floor = Level.Player().Y;
		CHECK(Level.StepUntil([&] { return Level.Player().Y < Floor - 4 * Tile; }, 0, 200));
	}

	SECTION("a bridge over a gap")
	{
		// As taut as the game's own.
		constexpr uint32 Taut = 15 << 7;
		const auto Width = GENERATE(range(uint32{3}, uint32{10}));
		const auto Beyond = static_cast<int32>(Near + Width);
		const bool bIsThere = GENERATE(true, false);
		CAPTURE(Width, bIsThere);
		for (int32 X = Near; X < Beyond; ++X)
		{
			Level.Open(X, Row + 1);
		}
		Level.Put(Near, Row + 1, bIsThere ? With(Thing::Bridge, Width | Taut) : 0);
		Level.Begin();
		// Wherever their steps end, the ground's edge does not stop them.
		Level.Player().X += static_cast<int16>(GENERATE(0, 1, 2, 3, 4, 5));
		CHECK(Level.StepUntil([&] { return Level.Player().X > (Beyond + 1) * Tile && Level.Player().Y < (Row + 1) * Tile; }, Key::Right, 200) == bIsThere);
	}

	SECTION("but not a bridge of no width, whoever falls past it")
	{
		constexpr int32 MiddleOfPlayer = 16;
		Level.Put(Near, Row - 1, With(Thing::Bridge, 0));
		Level.Begin();
		for (int32 Aside = -2; Aside <= 2; ++Aside)
		{
			Level.Player().X = static_cast<int16>(Near * Tile - MiddleOfPlayer + Aside);
			Level.Player().Y = static_cast<int16>((Row - 5) * Tile);
			CHECK(Level.StepUntil([&] { return Level.Player().Y > (Row - 1) * Tile; }, 0, 200));
		}
	}

	SECTION("a warp, and a tube")
	{
		constexpr uint32 Number = 3;
		Level.Put(Near, Row, With(Thing::Warp, Number));
		Level.Put(Near + 60, Row - 4, With(Thing::WarpTarget, Number));
		Level.Put(Near + 66, Row, With(Thing::Tube, 10));
		Level.Begin();
		CHECK(Level.StepUntil([&] { return Level.Player().X > (Near + 58) * Tile; }, Key::Right, 200));
		// The view goes along.
		CHECK(std::abs(Level.State->Camera.X - Level.Player().X) < 400);
		REQUIRE(Level.StepUntil([&] { return Level.Player().X >= (Near + 66) * Tile; }, Key::Right, 200));
		const int32 InTube = Level.Player().X;
		Level.Step(0, 12);
		CHECK(Level.Player().X > InTube + 3 * Tile);
	}
}

TEST_CASE("What is of use in the second game is of use in the first", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	CAPTURE(Kind);
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});
	const auto Take = [&Level](uint32 Word)
	{
		Level.Put(Near, Row, Word);
		Level.Begin();
		Level.Player().Health = 9;
		const Jazz1::FPlayer Was = Level.Player();
		Level.Step(Key::Right, 90);
		return Was;
	};

	SECTION("carrots")
	{
		const Jazz1::FPlayer Was = Take(Thing::Carrot);
		CHECK(Level.Player().Health == Was.Health + HealthOfHeart);
	}
	SECTION("lives")
	{
		const Jazz1::FPlayer Was = Take(Thing::ExtraLife);
		CHECK(Level.Player().Lives == Was.Lives + 1);
	}
	SECTION("gems")
	{
		const Jazz1::FPlayer Was = Take(Thing::RedGem);
		CHECK(Level.Player().Score > Was.Score);
	}
	SECTION("ammunition, which comes to the hand of who had none")
	{
		const Jazz1::FPlayer Was = Take(Thing::IceAmmo);
		int32 More = 0;
		for (std::size_t Weapon = 1; Weapon < Was.Ammo.size(); ++Weapon)
		{
			More += Level.Player().Ammo[Weapon] - Was.Ammo[Weapon];
		}
		CHECK(More > 0);
		CHECK(Level.Player().Weapon != 0);
		CHECK(Level.Player().Ammo[Level.Player().Weapon] > 0);
	}
	SECTION("boxes that have to be shot")
	{
		Level.Put(Near, Row, GENERATE(Thing::FireShield, Thing::GunCrate));
		Level.Begin();
		const Jazz1::FPlayer Was = Level.Player();
		PlayWith(Level, Shoots, 200);
		Level.Step(Key::Right, 90);
		const auto Sum = [](const Jazz1::FPlayer& P) { int32 All = P.ShieldHits; std::ranges::for_each(P.Ammo, [&All](uint16 Each) { All += Each; }); return All; };
		CHECK(Sum(Level.Player()) > Sum(Was));
		CHECK(Level.Player().Score > Was.Score);
	}
}

TEST_CASE("Enemies of the second game hurt, and are shot, by the first's rules", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	CAPTURE(Kind);
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});

	SECTION("one who walks into them")
	{
		const bool bIsSpikes = GENERATE(false, true);
		Level.Put(Near, bIsSpikes ? Row + 1 : Row, bIsSpikes ? Thing::Hurts : Thing::Turtle);
		Level.Begin();
		const int32 Health = Level.Player().Health;
		CHECK(Level.StepUntil([&] { return Level.Player().Health < Health; }, Key::Right, 120));
		CHECK(Level.Player().Health == Health - HealthOfHeart);
		CHECK(Level.Player().SafeTime > 0);
	}

	SECTION("one who fires")
	{
		Level.Put(Near, Row, Thing::Turtle);
		Level.Begin();
		REQUIRE(Level.StepUntil([&] { return Level.CountOf(Thing::Turtle) == 1; }, 0, 10));
		PlayWith(Level, Shoots, 300);
		CHECK(Level.Player().Score > 0);
		CHECK(Level.CountOf(Thing::Turtle) == 0);
	}

	SECTION("and a bird from a cage takes a hit")
	{
		Level.Put(Near, Row, Thing::Cage);
		Level.Put(Near + 12, Row + 1, Thing::Hurts);
		Level.Begin();
		PlayWith(Level, Shoots, 300);
		REQUIRE(Level.Things()->Players[0].bHasBird);
		const int32 Health = Level.Player().Health;
		CHECK(Level.StepUntil([&] { return Level.Player().SafeTime > 0; }, Key::Right, 200));
		CHECK(Level.Player().Health == Health);
		CHECK_FALSE(Level.Things()->Players[0].bHasBird);
	}
}

TEST_CASE("Every weapon of either game strikes the second's things", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	const uint8 Weapon = GENERATE(range(uint8{0}, uint8{Jazz1::WeaponCount}));
	CAPTURE(Kind, int32{Weapon});
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});
	for (int32 X = Near - 3; X < Near + 4; ++X)
	{
		Level.Put(X, Row, Thing::Turtle);
	}
	// They walk out of the reach of flames and of what lies on the ground, which boxes don't. Ice does nothing to a box.
	constexpr uint8 IceOfSecond = Jazz1::FirstLentWeapon;
	Level.Put(FAnnexLevel::Column + 1, Row, Weapon == IceOfSecond ? 0 : Thing::GunCrate);
	Level.Begin();
	if (Weapon >= Jazz1::FirstLentWeapon && !Level.Guests[0]->Fires(Weapon))
	{
		return;
	}
	Level.Player().Ammo[Weapon] = 40;
	Level.Player().Weapon = Weapon;
	const bool bIsWeapon = Weapon < 6 || Weapon >= Jazz1::FirstLentWeapon;
	bool bInIce = false;
	for (int32 Step = 0; bIsWeapon && Step < 400; ++Step)
	{
		// Nobody dies of standing among them.
		Level.Player().Health = Level.Player().FullHealth;
		Level.Step(Shoots(Step));
		if (Step % 40 == 0)
		{
			const std::shared_ptr<const Jazz2::FPlayState> Now = Level.Things();
			bInIce = bInIce || std::ranges::any_of(Now->Objects, [](const Jazz2::FObject& O) { return O.Number == Thing::Turtle && O.Frozen != 0; });
		}
	}
	CHECK((Level.Player().Score > 0 || bInIce) == bIsWeapon);
}

TEST_CASE("Signs of the second game end levels of the first, and begin lives there", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	CAPTURE(Kind);
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});

	SECTION("the end")
	{
		const uint32 Word = GENERATE(Thing::EndSign, Thing::LevelEnds, With(Thing::EndSign, 1), With(Thing::LevelEnds, 1));
		CAPTURE(Word);
		const bool bHasSecret = GENERATE(false, true);
		Level.World.Value().Level.SecretWorld = bHasSecret ? 16 : 0;
		Level.World.Value().Level.SecretLevel = 0;
		Level.Put(Near, Row, Word);
		Level.Begin();
		const auto IsOver = [&] { return Level.State->End.Phase != Jazz1::EEndPhase::None || Level.State->LeaveTime != 0; };
		for (int32 Step = 0; Step < 300 && !IsOver(); ++Step)
		{
			Level.Step((Word & 0xff) == Thing::EndSign ? Shoots(Step) : int32{Key::Right});
		}
		CHECK(IsOver());
		CHECK((Level.State->LeaveTime != 0) == (bHasSecret && Word >> 12 != 0));
	}

	SECTION("a new beginning")
	{
		Level.Put(Near, Row, Thing::SaveSign);
		Level.Begin();
		const int32 Was = Level.Player().Checkpoint.X;
		Level.Step(Key::Right, 60);
		Level.Step(0, 150);
		CHECK(Level.Player().Checkpoint.X > Was + 3 * Tile);
		CHECK(Level.Player().Checkpoint.X < (Near + 2) * Tile);
	}
}

TEST_CASE("Two who play together each meet the second game's things for themselves", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	FAnnexLevel Level(Game, {VisitorKinds[0], VisitorKinds[1]});
	Level.Put(Near, Row, Thing::RedSpring);
	Level.Put(Near + 5, Row, Thing::Carrot);
	Level.Put(FAnnexLevel::Column - 6, Row, Thing::Turtle);
	Level.Begin();
	Level.Player(1).Health = 9;
	Level.Player(0).Health = 9;
	const int32 Floor = Level.Player(0).Y;
	// The second goes to the right, and the first stays.
	int32 HighestOfFirst = Floor;
	int32 HighestOfSecond = Floor;
	for (int32 Step = 0; Step < 90; ++Step)
	{
		Jazz1::FPlayInput Input{0, false};
		Input.KeysOfOthers[0] = Key::Right;
		Level.StepAll(Input);
		HighestOfFirst = std::min<int32>(HighestOfFirst, Level.Player(0).Y);
		HighestOfSecond = std::min<int32>(HighestOfSecond, Level.Player(1).Y);
	}
	CHECK(HighestOfSecond < Floor - 5 * Tile);
	CHECK(HighestOfFirst > Floor - Tile);
	CHECK(Level.Player(0).X == FAnnexLevel::Column * Tile);
	CHECK(Level.Player(1).X > Near * Tile);
}

TEST_CASE("A level goes on with the second game's things as they were when it was saved", "[Lent][Jazz1][Saves]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Kind = GENERATE(range(std::size_t{0}, VisitorKinds.size()));
	CAPTURE(Kind);
	const auto Fill = [&](FAnnexLevel& Level)
	{
		constexpr std::array Words{Thing::RedGem, Thing::Turtle, Thing::GunCrate, Thing::Carrot, With(Thing::GemBarrel, 0x1111), Thing::RedSpring, Thing::Turtle, Thing::Cage, Thing::RedGem};
		for (std::size_t Index = 0; Index < Words.size(); ++Index)
		{
			Level.Put(Near + 3 * static_cast<int32>(Index), Row, Words[Index]);
		}
		Level.Begin();
	};
	FAnnexLevel Level(Game, {VisitorKinds[Kind]});
	Fill(Level);
	Level.Step(Key::Right, 60);
	PlayWith(Level, Shoots, 100);
	const Jazz1::FPlayState Then = *Level.State;
	const std::vector<uint8> Kept = Level.Annex->Keep();

	FAnnexLevel Again(Game, {VisitorKinds[Kind]});
	Fill(Again);
	*Again.State = Then;
	Again.Annex->GoOn(Kept);
	CHECK((Again.Annex->Keep() == Kept));
	const auto Places = [](const FAnnexLevel& Of)
	{
		std::vector<std::array<int32, 4>> All;
		const std::shared_ptr<const Jazz2::FPlayState> Now = Of.Things();
		for (const Jazz2::FObject& O : Now->Objects)
		{
			O.Behaviour != Jazz2::EBehaviour::None ? All.push_back({O.Number, O.X, O.Y, int32{O.State}}) : void();
		}
		return All;
	};
	int32 Alike = 0;
	constexpr int32 Steps = 200;
	for (int32 Step = 0; Step < Steps; ++Step)
	{
		Level.Step();
		Again.Step();
		Alike += Places(Level) == Places(Again) && Level.Player().X == Again.Player().X && Level.Player().Y == Again.Player().Y ? 1 : 0;
	}
	CHECK(Alike == Steps);
	CHECK(Level.Player().Score == Again.Player().Score);
	CHECK(Places(Level).size() > 3);
	// Guests themselves begin anew, and what they come to is there for them.
	Level.Step(Key::Right, Steps);
	Again.Step(Key::Right, Steps);
	CHECK(Places(Level).size() == Places(Again).size());

	// What a file has that nobody has written changes nothing.
	const std::vector<uint8> Now = Again.Annex->Keep();
	Again.Annex->GoOn(std::span(Kept).first(Kept.size() / 2));
	Again.Annex->GoOn({});
	CHECK((Again.Annex->Keep() == Now));
}

TEST_CASE("The second game's things are seen in the first's picture, in their own colours", "[Lent][Jazz1][Picture]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	FAnnexLevel Level(Game, {VisitorKinds[1]});
	Level.Put(Near, Row, Thing::Turtle);
	Level.Put(Near + 3, Row, Thing::RedSpring);
	Level.Begin();
	const TResult<Jazz1::FPlayArt> Art = Jazz1::LoadPlayArt(Game.Folder, Level.World.Value());
	REQUIRE(Art);
	Jazz1::FPlayPicture Picture(Level.World.Value(), Art.Value());
	Picture.SetGuest(*Level.State, Level.Guests[0].get());
	Picture.Begin(*Level.State, std::nullopt);
	Level.Step();
	Picture.Step(*Level.State, *Level.Output);
	Picture.SetAnnex(*Level.State, Level.Annex.get());
	constexpr int32 UntilAllIsLit = 80;
	for (int32 Step = 0; Step < UntilAllIsLit; ++Step)
	{
		Level.Step();
		Picture.Step(*Level.State, *Level.Output);
	}
	const FFrame& Frame = Picture.Latest();
	// On the display each of a colour's parts has eight bits and not six.
	FColour Known = Level.Annex->Colours()[0x20];
	std::ranges::for_each(Known, [](uint8& Part) { Part = static_cast<uint8>(Part << 2 | Part >> 4); });
	int32 Theirs = 0;
	for (const FFrameItem& Item : Frame.Items)
	{
		REQUIRE((Item.Kind != EFrameItem::Image || Item.Image == FFrameItem::None || Item.Image < Picture.Sheet().ImageCount()));
		CHECK(Item.Ink.Colours < Frame.Colours.size());
		Theirs += Item.Ink.Colours < Frame.Colours.size() && Frame.Colours[Item.Ink.Colours][0x20] == Known ? 1 : 0;
	}
	CHECK(Theirs >= 2);
}

TEST_CASE("Nothing that levels can have of the second game does any harm to the first", "[Lent][Jazz1]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const uint32 Seed = GENERATE(range(1u, 7u));
	CAPTURE(Seed);
	std::minstd_rand Dice(Seed * 7919);
	FAnnexLevel Level(Game, Seed % 3 == 0 ? std::vector<FVisitorKind>{VisitorKinds[2], VisitorKinds[0]} : std::vector<FVisitorKind>{VisitorKinds[Seed % 3]});
	for (int32 Y = Row - 10; Y <= Row; ++Y)
	{
		for (int32 X = FAnnexLevel::Column - 60; X < FAnnexLevel::Column + 60; ++X)
		{
			const auto Word = static_cast<uint32>(Dice()) << 12 | static_cast<uint32>(Dice()) % 256;
			const bool bIsEmpty = Dice() % 3 != 0 || !Guests::CanBeLent(Word);
			Level.Put(X, Y, bIsEmpty ? 0 : Word);
			if (Dice() % 16 == 0 && std::abs(X - FAnnexLevel::Column) > 1)
			{
				Level.Block(X, Y);
			}
		}
	}
	Level.Begin(static_cast<Jazz1::EDifficulty>(Dice() % 4));
	uint32 Keys = 0;
	for (int32 Step = 0; Step < 2500; ++Step)
	{
		constexpr uint32 AnyKeys = Key::Left | Key::Right | Key::Up | Key::Down | Key::Jump | Key::Fire | Key::NextWeapon;
		Keys = Step % 20 == 0 ? static_cast<uint32>(Dice()) & AnyKeys : Keys;
		Jazz1::FPlayInput Input{Keys, false};
		Input.KeysOfOthers[0] = static_cast<uint32>(Dice()) & AnyKeys;
		Level.StepAll(Input);
		Jazz1::FPlayer& P = Level.Player();
		P.Lives = 5;
		REQUIRE(P.Health <= P.FullHealth);
		if (Level.State->LeaveTime != 0 || Level.State->End.Phase != Jazz1::EEndPhase::None)
		{
			Level.State->LeaveTime = 0;
			Level.State->End = {};
		}
	}
	CHECK(Level.Things() != nullptr);
}
