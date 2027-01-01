#include "Episodes/ThingSource.h"
#include "Support/FirstThingKinds.h"

#include <algorithm>
#include <random>
#include <set>

using namespace Carrotus;
using namespace Carrotus::Tests;
using namespace Carrotus::Tests::Lent;
using Jazz2::FPlayerInput;

namespace
{
	constexpr int32 Tile = FHostLevel::TileSize;
	constexpr int32 Row = FHostLevel::Row;
	constexpr FPlayerInput Still{};

	void PlayWith(FHostLevel& Level, FPlayerInput (*Keys)(int32), int32 Steps)
	{
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Level.Step(Keys(Step));
		}
	}
}

TEST_CASE("A level of the second game names things of the first, and has those that can be there", "[Episodes][Lent]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::string Lines = "from = \"jazz2/castle1.j2l\"\nbegins = \"empty\"\nthing.128 = \"jazz1/level0.000/2\"\nthing.129 = \"jazz1/level0.002/9\"\nthing.130 = \"jazz1/level0.000/15\"\n"
							  "[events]\n5: @128 @129 @130 @131 @12 117~2 @128\n";
	const Episodes::FLevelText Text(std::span(reinterpret_cast<const uint8*>(Lines.data()), Lines.size()));
	const auto Others = [First](EEdition Edition) { return Edition == EEdition::Jazz1 ? std::optional(*PlayerGames().Find(Edition)) : std::nullopt; };
	TResult<Episodes::FSecondBuild> Build = Episodes::BuildSecond(Game.Folder, Text, {}, Others);
	REQUIRE(Build);
	const Jazz2::FLevelFile& Level = Build.Value().Level;
	REQUIRE(Level.Lent != nullptr);
	const std::vector<Guests::FFirstThings::FPlaced>& Placed = Level.Lent->Placed;
	REQUIRE(Placed.size() == 3);
	CHECK(Placed[0].TileX == 0);
	CHECK(Placed[1].TileX == 1);
	CHECK(Placed[2].TileX == 6);
	CHECK(Placed[2].TileY == 5);
	CHECK(Placed[0].Number == Placed[2].Number);
	const Jazz1::FLevel& Stage = Level.Lent->World.Level;
	CHECK(Stage.Events[Placed[0].Number].Points == 10);
	CHECK(Stage.Events[Placed[1].Number].Kind == Kind::Health);
	// A block that breaks, a number without a source, and what is no number of one.
	CHECK(Build.Value().Unread == 3);
	const auto Width = static_cast<std::size_t>(Level.Layers[Jazz2::PlayLayer].Width);
	CHECK(Level.Events[5 * Width + 5] == (117 | 2 << 8));
	CHECK(std::ranges::none_of(Level.Events, Episodes::IsOfFirstGame));

	// Who does not have the first game goes without them.
	Build = Episodes::BuildSecond(Game.Folder, Text);
	REQUIRE(Build);
	CHECK(Build.Value().Level.Lent == nullptr);
	CHECK(Build.Value().Unread == 6);
}

TEST_CASE("There is room for only so many things of the first game in a level of the second", "[Episodes][Lent]")
{
	CARROTUS_REQUIRE_EDITION(First, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	Episodes::FLevelHead Head;
	Head.Model = {EEdition::Jazz2, "castle1.j2l"};
	constexpr std::array Homes{"level0.000", "level0.001", "level0.002", "level0.004", "level0.005", "level0.006"};
	Episodes::FThingSources Sources;
	for (uint32 Thing = Episodes::FirstBroughtThing; Thing <= Episodes::LastBroughtThing; ++Thing)
	{
		Sources[Thing] = {{EEdition::Jazz1, Homes[Thing % Homes.size()]}, static_cast<int32>(Thing / Homes.size())};
	}
	const auto Others = [](EEdition Edition)
	{
		const FInstalledEdition* const Found = PlayerGames().Find(Edition);
		return Found != nullptr ? std::optional(*Found) : std::nullopt;
	};
	const std::set<uint32> Some = Episodes::FindRoom(Folder, Head, Sources, Others);
	CHECK(Some.size() > 30);
	CHECK(Some.size() < Sources.size());
	CHECK(Episodes::FindRoom(Folder, Head, Sources).empty());
}

TEST_CASE("What moves players in the first game moves them in the second", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	FHostLevel Level(Game, {HostKinds[Who]});

	SECTION("springs")
	{
		Level.Put(Near, Row, Diamondus, EventOfKind(Diamondus, Kind::Spring));
		Level.Begin();
		// Whoever runs meets it whichever foot is up.
		Level.Step(Still, 60 + GENERATE(0, 5, 11, 17, 23));
		const int32 Floor = Level.Y();
		CHECK(Level.StepUntil([&] { return Level.Y() < Floor - 4 * Tile; }, Right, 200));
	}

	SECTION("a fan that carries them up")
	{
		const int32 Fan = EventWhere(Letni, [](const Jazz1::FEvent& Event) { return Event.Kind == Kind::Fan && Event.Direction == 0; });
		for (int32 Up = 0; Up < 8; ++Up)
		{
			Level.Put(Near, Row - Up, Letni, Fan);
		}
		Level.Begin();
		Level.PutAt(Near, Row);
		const int32 Floor = Level.Y();
		CHECK(Level.StepUntil([&] { return Level.Y() < Floor - 4 * Tile; }, Still, 300));
	}

	SECTION("wind and belts")
	{
		const bool bIsWind = GENERATE(true, false);
		const std::string_view Home = bIsWind ? Letni : Technoir;
		const int32 Number = EventWhere(Home, [bIsWind](const Jazz1::FEvent& Event) { return Event.Kind == (bIsWind ? Kind::Fan : Kind::Belt) && Event.Direction > 0; });
		for (int32 X = -2; X < 12; ++X)
		{
			Level.Put(Near + X, Row, Home, Number);
		}
		Level.Begin();
		Level.PutAt(Near, Row);
		const int32 Was = Level.X();
		Level.Step(Still, 200);
		CHECK(Level.X() > Was + 2 * Tile);
	}

	SECTION("a bridge over a gap")
	{
		const bool bIsThere = GENERATE(true, false);
		CAPTURE(bIsThere);
		const int32 Bridge = EventWhere(Diamondus, [](const Jazz1::FEvent& Event) { return Event.Behaviour == Behaviour::Bridge; });
		const int32 Width = EventOf(Diamondus, Bridge).A * EventOf(Diamondus, Bridge).C * Jazz1::PixelsPerColumn / Tile;
		CAPTURE(Width);
		REQUIRE(Width > 1);
		for (int32 X = Near; X < Near + Width; ++X)
		{
			Level.Open(X, Row + 1);
		}
		if (bIsThere)
		{
			Level.Put(Near, Row + 1, Diamondus, Bridge);
		}
		Level.Begin();
		CHECK(Level.StepUntil([&] { return Level.X() > (Near + Width + 1) * Tile && Level.Y() < (Row + 1) * Tile; }, Right, 300) == bIsThere);
	}

	SECTION("a platform that swings")
	{
		Level.Put(FHostLevel::Column + 1, Row - 4, Medivo, EventOfKind(Medivo, Kind::Platform));
		Level.Begin();
		for (int32 X = FHostLevel::Column - 12; X < FHostLevel::Column + 14; ++X)
		{
			Level.Open(X, Row + 1);
		}
		int32 Carried = 0;
		Level.Player().Y = (Row - 6) * Tile * FHostLevel::Pixel;
		for (int32 Step = 0; Step < 400; ++Step)
		{
			Level.Step();
			Carried += Level.State->First.Regions[0].Play.Player.bOnPlatform ? 1 : 0;
			if (Carried == 0 && Level.Y() > (Row - 1) * Tile)
			{
				Level.Player().Y = (Row - 7) * Tile * FHostLevel::Pixel;
			}
		}
		CHECK(Carried > 100);
	}
}

TEST_CASE("What is of use in the first game is of use in the second", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	FHostLevel Level(Game, {HostKinds[Who]});
	const auto Take = [&Level](std::string_view Home, uint8 Of)
	{
		Level.Put(Near, Row, Home, EventOfKind(Home, Of));
		Level.Begin();
		Level.Player().Health = 2;
		const Jazz2::FPlayer Was = Level.Player();
		Level.Step(Right, 60);
		return Was;
	};

	SECTION("carrots")
	{
		const Jazz2::FPlayer Was = Take(Diamondus, Kind::Health);
		CHECK(Level.Player().Health == Was.Health + 1);
	}
	SECTION("lives")
	{
		const Jazz2::FPlayer Was = Take(SecondOfDiamondus, Kind::Life);
		CHECK(Level.Player().Lives == Was.Lives + 1);
	}
	SECTION("points")
	{
		const Jazz2::FPlayer Was = Take(Diamondus, Kind::Item);
		CHECK(Level.Player().Score > Was.Score);
	}
	SECTION("ammunition, which comes to the hand of who had none")
	{
		const Jazz2::FPlayer Was = Take(Diamondus, Kind::FirstAmmo);
		int32 More = 0;
		for (std::size_t Weapon = 1; Weapon < Was.Ammo.size(); ++Weapon)
		{
			More += Level.Player().Ammo[Weapon] - Was.Ammo[Weapon];
		}
		CHECK(More > 0);
		CHECK(Level.Player().Weapon != 0);
	}
	SECTION("faster fire")
	{
		const Jazz2::FPlayer Was = Take(Diamondus, Kind::RapidFire);
		CHECK(Level.Player().FireDelay == Was.FireDelay - 3);
	}
	SECTION("safety")
	{
		Take(Diamondus, Kind::Safety);
		CHECK(Level.Player().Invincible > 100);
		CHECK(Level.Player().Invincible < 2000);
	}
	SECTION("fast feet")
	{
		Level.Put(Near, Row, Letni, EventOfKind(Letni, Kind::FastFeet));
		Level.Begin();
		PlayWith(Level, Shoots, 100);
		Level.Step(Right, 60);
		CHECK(Level.State->First.Visitors[0].FastFeet > 100);
		const int32 Was = Level.X();
		Level.Step(Right, 60);
		// As fast as with the running key.
		CHECK(Level.X() - Was > 60 * 3);
	}
	SECTION("a board")
	{
		Take(Medivo, Kind::Board);
		CHECK(Level.Player().Riding == Jazz2::FPlayer::RidesAirboard);
	}
	SECTION("boxes that have to be shot")
	{
		Level.Put(Near, Row, Diamondus, EventOfKind(Diamondus, Kind::BouncerCrate));
		Level.Begin();
		const auto Sum = [&Level] { int32 All = 0; std::ranges::for_each(std::span(Level.Player().Ammo).subspan(1), [&All](int32 Each) { All += Each; }); return All; };
		const int32 Was = Sum();
		PlayWith(Level, Shoots, 100);
		Level.Step(Right, 60);
		CHECK(Sum() > Was + 5);
	}
}

TEST_CASE("Enemies of the first game hurt, and are shot, by the second's rules", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	FHostLevel Level(Game, {HostKinds[Who]});

	SECTION("one who walks into them")
	{
		Level.Put(Near, Row, Diamondus, Turtle());
		Level.Begin();
		const int32 Health = Level.Player().Health;
		CHECK(Level.StepUntil([&] { return Level.Player().Health < Health; }, Right, 120));
		CHECK(Level.Player().Health == Health - 1);
		CHECK(Level.Player().Dying != 0);
		Level.Step(Still, 30);
		CHECK(Level.Player().Health == Health - 1);
	}

	SECTION("one who fires")
	{
		Level.Put(Near, Row, Diamondus, Turtle());
		Level.Begin();
		REQUIRE(Level.StepUntil([&] { return Level.CountOf(IsEnemy) == 1; }, Still, 10));
		PlayWith(Level, Shoots, 300);
		CHECK(Level.Player().Score > 0);
		CHECK(Level.CountOf(IsEnemy) == 0);
	}

	SECTION("one who comes down on them")
	{
		constexpr int32 Turtles = 3;
		for (int32 X = 0; X < Turtles; ++X)
		{
			Level.Put(Near + X, Row, Diamondus, Turtle());
		}
		Level.Begin();
		Level.PutAt(Near + 1, Row - 6);
		const int32 Health = Level.Player().Health;
		Level.Step(Still, 5);
		Level.Step({.Y = 1}, 1);
		Level.Step({.Y = 1, .bJump = true}, 60);
		if (HostKinds[Who].Style == EPlayStyle::SecondGame)
		{
			CHECK(Level.CountOf(IsEnemy) < Turtles);
			CHECK(Level.Player().Health == Health);
		}
	}

	SECTION("and a shield or a bird takes a hit")
	{
		const bool bIsBird = GENERATE(true, false);
		CAPTURE(bIsBird);
		Level.Put(Near, Row, bIsBird ? Diamondus : SecondOfDiamondus, EventOfKind(bIsBird ? Diamondus : SecondOfDiamondus, bIsBird ? Kind::Bird : Kind::SmallShield));
		Level.Begin();
		PlayWith(Level, Shoots, 100);
		Level.Step(Right, 60);
		const auto Now = [&Level]() -> const Jazz1::FPlayer& { return Level.State->First.Regions[0].Play.Player; };
		REQUIRE((bIsBird ? Now().Bird : Now().SmallShield) > 0);
		const int32 Health = Level.Player().Health;
		constexpr uint32 Hurts = 2;
		// It is their own game that hurts them here.
		Level.State->Events[static_cast<std::size_t>((Row + 1) * Level.Width + Level.X() / Tile)] = Hurts;
		Level.State->Events[static_cast<std::size_t>(Row * Level.Width + Level.X() / Tile)] = Hurts;
		Level.Step(Still, 40);
		CHECK(Level.Player().Health == Health);
		CHECK((bIsBird ? Now().Bird : Now().SmallShield) <= 0);
	}
}

TEST_CASE("Every weapon of either game strikes the first's things in the second", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	const bool bOwnArms = GENERATE(true, false);
	const int32 Weapon = GENERATE(range(0, 9));
	CAPTURE(Who, Weapon, bOwnArms);
	FHostLevel Level(Game, {HostKinds[Who]});
	for (int32 X = Near - 3; X < Near + 4; ++X)
	{
		Level.Put(X, Row, Diamondus, Turtle());
	}
	Level.Put(FHostLevel::Column + 1, Row, Diamondus, EventOfKind(Diamondus, Kind::BouncerCrate));
	Level.Begin();
	if (!bOwnArms)
	{
		static const std::shared_ptr<const Jazz2::FFirstJazz> Jazz = InviteFirstJazz(Game);
		Level.World.FirstJazz = Jazz;
		if (!Level.World.Bank.IsLoaded(Jazz2::Character::FirstJazz))
		{
			Level.World.Bank.Add(Jazz2::Character::FirstJazz, Jazz2::PicturesOf(Jazz));
		}
		Level.World.Arms = EPlayStyle::FirstGame;
	}
	Level.Player().Ammo[static_cast<std::size_t>(Weapon)] = 600;
	Level.Player().Weapon = Weapon;
	bool bInIce = false;
	for (int32 Step = 0; Step < 400; ++Step)
	{
		// Nobody dies of standing among them.
		Level.Player().Health = 5;
		Level.Step(Shoots(Step));
		const Jazz1::FPlayState& Play = Level.State->First.Regions[0].Play;
		bInIce = bInIce || std::ranges::any_of(Play.ObjectFrozen, [](uint8 Steps) { return Steps != 0; });
	}
	CHECK((Level.Player().Score > 0 || bInIce));
}

TEST_CASE("Signs of the first game end levels of the second, and begin lives there", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	FHostLevel Level(Game, {HostKinds[Who]});

	SECTION("the end")
	{
		const bool bIsExit = GENERATE(false, true);
		const bool bHasSecret = GENERATE(false, true);
		CAPTURE(bIsExit, bHasSecret);
		const std::string_view Home = bIsExit ? SecondOfDiamondus : Diamondus;
		Level.Put(Near, Row, Home, EventOfKind(Home, bIsExit ? Kind::Exit : Kind::EndSign));
		Level.Begin();
		Level.World.Level.SecretLevel = bHasSecret ? "secret" : "";
		for (int32 Step = 0; Step < 400 && Level.State->LevelEnd == Jazz2::ELevelEnd::NotYet; ++Step)
		{
			Level.Step(Step < 150 ? Shoots(Step) : Right);
		}
		REQUIRE(Level.State->LevelEnd == Jazz2::ELevelEnd::Finished);
		CHECK(Level.State->Destination == (bIsExit && bHasSecret ? Jazz2::EDestination::SecretLevel : Jazz2::EDestination::Next));
	}

	SECTION("a new beginning")
	{
		Level.Put(Near, Row, Diamondus, EventOfKind(Diamondus, Kind::Checkpoint));
		Level.Begin();
		PlayWith(Level, Shoots, 150);
		Level.Step(Right, 60);
		CHECK(Level.Player().HomeX / FHostLevel::Pixel > (Near - 2) * Tile);
		CHECK(Level.Player().HomeX / FHostLevel::Pixel < (Near + 3) * Tile);
	}
}

TEST_CASE("Two who play together each meet the first game's things for themselves", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	FHostLevel Level(Game, {HostKinds[0], HostKinds[1]});
	Level.Put(Near, Row, Diamondus, EventOfKind(Diamondus, Kind::Spring));
	Level.Put(Near + 4, Row, Diamondus, EventOfKind(Diamondus, Kind::Health));
	Level.Put(FHostLevel::Column - 6, Row, Diamondus, Turtle());
	Level.Begin();
	Level.Step(Still, 40);
	Level.Player(0).Health = 3;
	Level.Player(1).Health = 3;
	const int32 FirstAt = Level.X(0);
	const int32 Floor = Level.Y(0);
	int32 HighestOfFirst = Floor;
	int32 HighestOfSecond = Floor;
	// The second goes to the right, and the first stays.
	const std::array<FPlayerInput, 2> Keys{Still, Right};
	for (int32 Step = 0; Step < 60; ++Step)
	{
		Level.StepAll(Keys);
		HighestOfFirst = std::min(HighestOfFirst, Level.Y(0));
		HighestOfSecond = std::min(HighestOfSecond, Level.Y(1));
	}
	CHECK(HighestOfSecond < Floor - 4 * Tile);
	CHECK(HighestOfFirst > Floor - Tile);
	CHECK(std::abs(Level.X(0) - FirstAt) < Tile);
	CHECK(Level.X(1) > Near * Tile);
}

TEST_CASE("Things of the first game live everywhere in levels larger than its own", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const std::size_t Who = GENERATE(range(std::size_t{0}, HostKinds.size()));
	CAPTURE(Who);
	constexpr int32 Width = 900;
	constexpr int32 Height = 200;
	FHostLevel Level(Game, {HostKinds[Who]}, Width, Height);
	const int32 X = GENERATE(3, 226, 255, 256, 470, 700, 893);
	const int32 Y = GENERATE(2, 60, 64, 130, 196);
	CAPTURE(X, Y);
	// Others all over make it many regions.
	for (int32 At = 1; At < Width; At += 37)
	{
		for (int32 Down = 2; Down < Height - 2; Down += 23)
		{
			Level.Put(At, Down, Diamondus, EventOfKind(Diamondus, Kind::Item));
		}
	}
	for (int32 At = std::max(X - 3, 0); At < std::min(X + 4, Width); ++At)
	{
		Level.Block(At, Y + 1);
		Level.PutOwn(At, Y, 0);
	}
	Level.Put(X - 1, Y, Diamondus, Turtle());
	Level.Put(X + 3, Y, Diamondus, EventOfKind(Diamondus, Kind::Health));
	Level.Begin();
	CHECK(Level.State->First.Regions.size() > 8);
	Level.Player().Health = 3;
	Level.Player().X = (X + 3) * Tile * FHostLevel::Pixel;
	Level.Player().Y = (Y * Tile + Tile / 2) * FHostLevel::Pixel;
	CHECK(Level.StepUntil([&] { return Level.Player().Health == 4; }, Still, 5));
	const int32 Turtles = Level.CountOf(IsEnemy);
	CHECK(Turtles == 1);
	CHECK(Level.StepUntil([&] { return Level.Player().Health == 3; }, {.X = -1}, 100));
}

TEST_CASE("Nothing that levels can have of the first game does any harm to the second", "[Lent][Jazz2]")
{
	CARROTUS_REQUIRE_BOTH_GAMES();
	const uint32 Seed = GENERATE(range(1u, 10u));
	CAPTURE(Seed);
	constexpr std::array Homes{std::array{"jazz1/level0.000", "jazz1/level1.002"}, std::array{"jazz1/level0.001", "jazz1/level0.004"}, std::array{"jazz1/level0.003", "jazz1/level0.006"}};
	const auto& Two = Homes[Seed % Homes.size()];
	std::minstd_rand Dice(Seed * 7919);
	FHostLevel Level(Game, Seed % 3 == 0 ? std::vector<FHostKind>{HostKinds[0], HostKinds[1]} : std::vector<FHostKind>{HostKinds[Seed % 3]});
	for (int32 Y = Row - 10; Y <= Row; ++Y)
	{
		for (int32 X = FHostLevel::Column - 60; X < FHostLevel::Column + 60; ++X)
		{
			if (std::abs(X - FHostLevel::Column) > 1 && Dice() % 3 == 0)
			{
				Level.Put(X, Y, Two[Dice() % 2], 1 + static_cast<int32>(Dice() % 40));
			}
			if (std::abs(X - FHostLevel::Column) > 1 && Dice() % 16 == 0)
			{
				Level.Block(X, Y);
			}
		}
	}
	Level.Begin(static_cast<int32>(Dice() % 4));
	std::array<FPlayerInput, 2> Keys{};
	for (int32 Step = 0; Step < 2500; ++Step)
	{
		for (FPlayerInput& Each : Keys)
		{
			if (Dice() % 20 == 0)
			{
				Each = {.X = static_cast<int8>(Dice() % 3 - 1), .Y = static_cast<int8>(Dice() % 3 - 1), .bFire = Dice() % 2 == 0, .bNextWeapon = Dice() % 8 == 0, .bJump = Dice() % 2 == 0, .bRun = Dice() % 2 == 0};
			}
		}
		Level.StepAll(Keys);
		Level.Player().Lives = 5;
		Level.State->LevelEnd = Jazz2::ELevelEnd::NotYet;
		REQUIRE(Level.Player().Health <= 5);
		REQUIRE(Level.X() >= 0);
		REQUIRE(Level.X() < Level.Width * Tile);
	}
}
