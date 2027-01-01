#include "Jazz2/Picture/PlayPicture.h"
#include "Support/FirstJazzVisit.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <memory>
#include <vector>

using namespace Carrotus;
using namespace Carrotus::Jazz2;
using Tests::FSecondVisit;

namespace
{
	constexpr int32 Unit = 0x10000;
	constexpr int32 Blaster = 0;
	constexpr int32 Launcher = 1;
	constexpr int32 Ice = 2;
	constexpr int32 Missile = 4;
	constexpr int32 Toaster = 5;
	constexpr int32 Tnt = 6;
	constexpr int32 FlamesOfShot = 32;

	/** Somebody who carries the first game's weapons, and something that lasts to fire at. */
	struct FRange : FSecondVisit
	{
		static constexpr int32 Health = 100;
		static constexpr std::size_t Place = 200;

		FRange(const FPlayWorld& InWorld, int32 Character, int32 Weapon, int32 Shots = 10) : FSecondVisit(InWorld, Character)
		{
			Step({}, 150);
			Player().Weapon = Weapon;
			Player().Ammo[static_cast<std::size_t>(Weapon)] = Weapon == Toaster ? Shots * FlamesOfShot : Shots;
		}

		/** The target stays so many pixels ahead; with none there is nobody but the player. */
		void Fire(const FPlayerInput& Input, int32 Steps, int32 Ahead = 0)
		{
			for (; Steps > 0; --Steps)
			{
				std::vector<FObject>& Objects = State->Objects;
				for (FObject& Object : Objects)
				{
					const bool bOfShots = Object.Class == ObjectClass::Shot || Object.Class == ObjectClass::Vanishing || Object.Behaviour == EBehaviour::FirstShot || Object.Behaviour == EBehaviour::Tnt;
					Object.Behaviour = bOfShots ? Object.Behaviour : EBehaviour::None;
				}
				if (Ahead != 0)
				{
					FObject& Target = Objects[Place];
					Target = *std::ranges::find(World.Templates, EBehaviour::Turtle, &FObject::Behaviour);
					Target.X = Target.HomeX = Player().X + Ahead * Unit;
					Target.Y = Target.HomeY = Player().Y;
					Target.SpeedX = 0;
					Target.State = ObjectState::Walks;
					Target.Health = Health;
					Target.Maker = ObjectMaker::Level;
					Target.Frame = World.Bank.Animation(Target.Animation).FirstFrame;
					State->ObjectEnd = std::max<int32>(State->ObjectEnd, Place + 1);
				}
				Step(Input);
				Taken += Ahead != 0 ? Health - Objects[Place].Health : 0;
				for (const FSoundOrder& Sound : Output.Sounds)
				{
					Heard += Sound.Kind == FSoundOrder::EKind::Starts && World.FirstJazz != nullptr && Sound.Sample >= static_cast<int32>(World.FirstJazz->Set.FirstSample) ? 1 : 0;
				}
				Shown += static_cast<int32>(std::ranges::count_if(Output.Pictures, [this](const FPicture& Picture)
				{
					return World.Bank.IsOf(Picture.Frame, Character::FirstJazz) && Picture.Mode == EDrawMode::Plain && World.Bank.Frame(Picture.Frame).Width > 0;
				}));
			}
		}

		int32 Ammo() { return Player().Ammo[static_cast<std::size_t>(Player().Weapon)]; }
		int32 InFlight() const
		{
			return static_cast<int32>(std::ranges::count(State->Objects, EBehaviour::FirstShot, &FObject::Behaviour));
		}

		int32 Taken = 0;
		int32 Heard = 0;
		int32 Shown = 0;
	};

	constexpr int32 Everybody[] = {Character::Jazz, Character::Spaz, Character::Lori, Character::FirstJazz};
}

TEST_CASE("The first game's weapons fire in the second as at home", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	constexpr int32 Ahead = 120;
	for (const int32 Character : Everybody)
	{
		for (const int32 Weapon : {Blaster, Launcher, Missile, Toaster})
		{
			CAPTURE(Character, Weapon);
			// One shot a press, however long.
			FRange Held(World, Character, Weapon);
			const int32 Before = Held.Ammo();
			Held.Fire({.bFire = true}, 100, Ahead);
			CHECK(Held.Taken == (Weapon == Missile ? 2 : 1));
			CHECK(Before - Held.Ammo() == (Weapon == Toaster ? FlamesOfShot : 1));
			CHECK(Held.Heard >= 1);
			CHECK(Held.Shown > 5);
			// Every press fires, and what is taken for fast fire lets a held key do.
			FRange Pressed(World, Character, Weapon);
			for (int32 Press = 0; Press < 4; ++Press)
			{
				Pressed.Fire({.bFire = true}, 2, Ahead);
				Pressed.Fire({}, 4, Ahead);
			}
			Pressed.Fire({}, 100, Ahead);
			CHECK(Pressed.Taken >= 4);
			FRange Fast(World, Character, Weapon);
			Fast.Player().FireDelay -= 3;
			Fast.Fire({.bFire = true}, 3 * 0x10, Ahead);
			Fast.Fire({}, 100, Ahead);
			CHECK(Fast.Taken >= 3);
			// What hits nothing ends out of sight, or after many bounces.
			FRange Missed(World, Character, Weapon);
			Missed.Fire({.bFire = true}, 1);
			CHECK(Missed.InFlight() == (Weapon == Missile ? 2 : 1));
			Missed.Fire({}, 600);
			CHECK(Missed.InFlight() == 0);
		}
	}
}

TEST_CASE("A shot shines and so does what it bursts into, whoever's weapon it is", "[Jazz1][Jazz2][FirstJazz][Arms][Lights]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	for (const EPlayStyle Arms : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, Arms);
		FPlayPicture Picture(World, Tests::ReadArt(Game));
		for (const int32 Weapon : {Blaster, Launcher, Missile, Toaster})
		{
			CAPTURE(static_cast<int32>(Arms), Weapon);
			constexpr int32 Ahead = 80;
			FRange Range(World, Character::Spaz, Weapon);
			const auto Shining = [&]
			{
				Picture.Step(*Range.State, Range.Output);
				return std::ranges::count_if(Picture.Latest().Items, [](const FFrameItem& Item) { return Item.Ink.Shines != 0; });
			};
			Range.Fire({}, 1, Ahead);
			CHECK(Shining() == 0);
			Range.Fire({.bFire = true}, 1, Ahead);
			// The second game's come out of the gun a few steps after the key.
			for (int32 Step = 0; Step < 12 && Shining() == 0; ++Step)
			{
				Range.Fire({}, 1, Ahead);
			}
			for (int32 Step = 0; Step < 100 && Range.Taken == 0; ++Step)
			{
				CHECK(Shining() > 0);
				Range.Fire({}, 1, Ahead);
			}
			CHECK(Range.Taken > 0);
			// Flames go out without a burst.
			Range.Fire({}, 1, Ahead);
			CHECK((Shining() > 0 || (Weapon == Toaster && Arms == EPlayStyle::SecondGame)));
		}
	}
}

TEST_CASE("The first game's weapons fire upwards in the second", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	for (const int32 Character : Everybody)
	{
		for (const int32 Weapon : {Blaster, Launcher, Missile, Toaster})
		{
			CAPTURE(Character, Weapon);
			FRange Range(World, Character, Weapon);
			Range.Fire({.Y = -1}, 20);
			Range.Fire({.Y = -1, .bFire = true}, 1);
			REQUIRE(Range.InFlight() >= 1);
			const auto Shot = std::ranges::find(Range.State->Objects, EBehaviour::FirstShot, &FObject::Behaviour);
			const int32 X = Shot->X;
			int32 Highest = Shot->Y;
			CHECK(Highest < Range.Player().Y);
			for (int32 Step = 0; Step < 20 && Shot->Behaviour != EBehaviour::None && Shot->Class == ObjectClass::Shot; ++Step)
			{
				Range.Fire({.Y = -1}, 1);
				Highest = std::min(Highest, Shot->Y);
			}
			CHECK((Range.Player().Y - Highest) / Unit > 60);
			CHECK(std::abs(Shot->X - X) / Unit <= 24);
		}
	}
}

TEST_CASE("TNT of the first game strikes all that is in sight", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	const auto Taken = [&World](int32 Ahead, bool bPowered)
	{
		FRange Range(World, Character::Spaz, Tnt);
		// Away from the level's end, where the view stands still.
		Range.Player().X = World.RightEnd() / 2;
		Range.Player().PowerUp[Tnt] = bPowered ? 1 : 0;
		Range.Fire({}, 60);
		CHECK(Range.Output.Blast[0] == 0.0f);
		Range.Fire({.bFire = true}, 1, Ahead);
		CHECK(Range.Output.Blast[0] > 0.9f);
		Range.Fire({.bFire = true}, 59, Ahead);
		CHECK(Range.Output.Blast[0] == 0.0f);
		CHECK(Range.Ammo() == 9);
		CHECK(Range.Shown > 0);
		Range.Fire({}, 60);
		CHECK(Range.InFlight() == 0);
		return Range.Taken;
	};
	CHECK(Taken(30, false) == 2);
	CHECK(Taken(-250, false) == 2);
	CHECK(Taken(250, true) == 3);
	CHECK(Taken(600, false) == 0);
}

TEST_CASE("Blocks for one weapon give way to what stands for it", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	/** The event of a block that breaks, and where it says for which weapon. */
	constexpr uint32 ShotScenery = 0xb9;
	constexpr int32 WeaponShift = 12 + 15;
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	const auto Opens = [&World](int32 Weapon, int32 For)
	{
		FRange Range(World, Character::Lori, Weapon);
		const int32 TileX = Range.Player().X / Unit / 32 + 2;
		const int32 TileY = Range.Player().Y / Unit / 32;
		uint32& Word = Range.State->Events[static_cast<std::size_t>(TileY * World.TileColumns() + TileX)];
		Word = ShotScenery | static_cast<uint32>(For + 1) << WeaponShift;
		FObject& Block = Range.State->Objects[FRange::Place];
		Block = World.Templates[ShotScenery];
		Block.X = Block.HomeX = (TileX * 32 + 15) * Unit;
		Block.Y = Block.HomeY = (TileY * 32 + 15) * Unit;
		Block.Maker = ObjectMaker::Level;
		Range.State->ObjectEnd = std::max<int32>(Range.State->ObjectEnd, FRange::Place + 1);
		Range.Step({}, 20);
		const uint8 Whole = Block.State;
		for (int32 Press = 0; Press < 4; ++Press)
		{
			Range.Step({.bFire = true}, 2);
			Range.Step({}, 20);
		}
		return Block.Behaviour != EBehaviour::DestructibleScenery || Block.State != Whole;
	};
	for (const int32 Weapon : {Blaster, Launcher, Missile, Toaster, Tnt})
	{
		CAPTURE(Weapon);
		CHECK(Opens(Weapon, Weapon));
		CHECK(Opens(Weapon, Ice) == (Weapon == Tnt));
	}
}

TEST_CASE("What the first game has no weapon for stays the second's", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	const FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	const FPlayWorld Without = Tests::LevelWith(Game, "castle1", nullptr, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
	for (const int32 Weapon : {Ice, 3, 7, 8})
	{
		CAPTURE(Weapon);
		FRange Range(World, Character::Jazz, Weapon);
		Range.Fire({.bFire = true}, 1);
		CHECK(Range.InFlight() == 0);
		CHECK(Range.Ammo() == 9);
	}
	// A shield's shots are its own, and without the first game there is nothing to fire.
	FRange Shielded(World, Character::Jazz, Blaster);
	Shielded.Player().Shield = 1;
	Shielded.Player().ShieldTime = 1000;
	Shielded.Fire({.bFire = true}, 10);
	CHECK(Shielded.InFlight() == 0);
	FRange Alone(Without, Character::Jazz, Blaster);
	Alone.Fire({.bFire = true}, 1);
	CHECK(Alone.InFlight() == 0);
}

TEST_CASE("The options say whose weapons the second game's are, once both are beaten", "[Jazz1][Jazz2][FirstJazz][Arms][Style]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 OptionsLine = 3;
	constexpr int32 WeaponsLine = 5;
	const auto TurnIt = [](bool bBothThere, bool bBothBeaten)
	{
		Tests::FMadeUpHost Host;
		if (bBothThere)
		{
			Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1)};
		}
		Host.Chosen.Finished = {bBothBeaten, bBothBeaten};
		Tests::FShellRun Run = Tests::OpenJazz2(Host);
		// Past the films.
		Run.Step(200);
		Run.Tap("Escape", 8);
		Run.Tap("Escape", 100);
		Tests::GoToMainPage(Run);
		for (const int32 Line : {OptionsLine, WeaponsLine})
		{
			for (int32 Down = 0; Down < Line; ++Down)
			{
				Run.Tap("Down", 8);
			}
			Run.Tap("Enter", 60);
		}
		// Whose they are, and the third of them.
		Run.Tap("Enter", 20);
		for (int32 Down = 0; Down < 3; ++Down)
		{
			Run.Tap("Down", 8);
		}
		Run.Tap("Enter", 20);
		return Host.Chosen.Styles;
	};
	FPlayStyles Turned{.ArmsInSecondGame = EPlayStyle::FirstGame};
	Turned.EndlessInSecondGame.Turn(EArm::Seeker);
	CHECK(TurnIt(true, true) == Turned);
	CHECK(TurnIt(true, false) == FPlayStyles{});
	CHECK(TurnIt(false, true) == FPlayStyles{});
}

TEST_CASE("The second game's levels are played with the first's weapons", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr std::size_t Steps = 3000;
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	uint32 Seed = 40;
	for (const std::string_view Level : {"castle1", "carrot1", "labrat1", "colon1", "psych2", "beach", "diam1", "tube1", "medivo1", "jung1", "hell", "damn"})
	{
		CAPTURE(Level);
		const FPlayWorld World = Tests::LevelWith(Game, Level, Jazz, EPlayStyle::SecondGame, EPlayStyle::FirstGame);
		FSecondVisit Visit(World, Everybody[Seed % std::size(Everybody)]);
		int32 InFlight = 0;
		int32 Count = 0;
		for (const FPlayerInput& Input : Tests::HeldKeys(++Seed, Steps))
		{
			FPlayer& P = Visit.Player();
			P.Ammo.fill(50 * FlamesOfShot);
			P.Weapon = Count++ / 40 % 9;
			Visit.Step(Input);
			InFlight += static_cast<int32>(std::ranges::count(Visit.State->Objects, EBehaviour::FirstShot, &FObject::Behaviour));
		}
		CHECK(InFlight > 200);
	}
}
