#include "Jazz1/Shell/Shell.h"
#include "Jazz2/Shell/Shell.h"
#include "Support/FirstJazzVisit.h"
#include "Support/GuestRange.h"
#include "Support/Jazz2Shell.h"

#include <catch_amalgamated.hpp>

#include <algorithm>
#include <vector>

using namespace Carrotus;

namespace
{
	struct FEndless
	{
		uint8 Weapon;
		EArm Arm;
	};

	FArmSet AllArms()
	{
		FArmSet All;
		for (int32 Arm = 0; Arm < ArmCount; ++Arm)
		{
			All.Turn(static_cast<EArm>(Arm));
		}
		return All;
	}
}

TEST_CASE("A weapon without end goes on firing in the first game, and what was found of it stays", "[Jazz1][Jazz2][Guests][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(SecondFolder, EEdition::Jazz2);
	constexpr int32 Ahead = 10;
	constexpr int32 Presses = 6;
	const Tests::FJazz1Game Game = Tests::OpenJazz1(EEdition::Jazz1);
	for (const EPlayStyle Whose : {EPlayStyle::FirstGame, EPlayStyle::SecondGame})
	{
		for (const auto& [Weapon, Arm] : {FEndless{1, EArm::Toaster}, {2, EArm::Missile}, {3, EArm::Bouncer}, {5, EArm::Tnt}})
		{
			for (const uint16 Found : {uint16{0}, uint16{2}})
			{
				CAPTURE(static_cast<int32>(Whose), Weapon, Found);
				Tests::FGuestRange Range(Game, Jazz1::EHero::Spaz, EPlayStyle::SecondGame, Weapon, Found, Whose);
				FArmSet& Endless = Range.Visit.World.Value().Endless;
				Endless.Turn(Arm);
				for (int32 Press = 0; Press < Presses; ++Press)
				{
					// The first game's TNT gives way to another weapon each time.
					Range.Visit.State->Player.Weapon = Weapon;
					Range.Step(Jazz1::PlayKey::Fire, 40, Ahead);
					CHECK(Range.Visit.State->Panel.bEndless == (Range.Visit.Player().Weapon != 0));
					Range.Step(0, 60, Ahead);
				}
				CHECK(Range.Taken >= Presses);
				CHECK(Range.Visit.Player().Ammo[Weapon] == Found);
				// As found again, it is as if it had never been.
				Endless.Turn(Arm);
				Range.Visit.State->Player.Weapon = Weapon;
				Range.Step(0, 2, Ahead);
				CHECK(Range.Visit.Player().Weapon == (Found != 0 ? Weapon : 0));
			}
		}
	}
}

TEST_CASE("The next weapon can be one that nothing was found of, if it has no end", "[Jazz1][Arms]")
{
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz1);
	Tests::FGuestLevel Level(Tests::OpenJazz1(EEdition::Jazz1), 0, 0, nullptr);
	std::vector<int32> Seen;
	const auto Press = [&](int32 Key)
	{
		Level.Step(Key, 2);
		Level.Step(0, 4);
		return static_cast<int32>(Level.Player().Weapon);
	};
	CHECK(Press(Jazz1::PlayKey::NextWeapon) == 0);
	Level.World.Value().Endless.Turn(EArm::Missile);
	Level.World.Value().Endless.Turn(EArm::Tnt);
	CHECK(Press(Jazz1::PlayKey::NextWeapon) == 2);
	CHECK(Press(Jazz1::PlayKey::NextWeapon) == 5);
	CHECK(Press(Jazz1::PlayKey::NextWeapon) == 0);
	CHECK(Press(Jazz1::PlayKey::FirstWeapon << 2) == 2);
	CHECK(Press(Jazz1::PlayKey::FirstWeapon << 1) != 1);
}

TEST_CASE("A weapon without end goes on firing in the second game, and what was found of it stays", "[Jazz1][Jazz2][FirstJazz][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 Toaster = 5;
	constexpr int32 Tnt = 6;
	constexpr int32 FlamesOfShot = 32;
	constexpr int32 Presses = 6;
	const Tests::FJazz2Game Game = Tests::OpenJazz2(EEdition::Jazz2);
	const std::shared_ptr<const Jazz2::FFirstJazz> Jazz = Tests::InviteFirstJazz(Game);
	for (const EPlayStyle Whose : {EPlayStyle::SecondGame, EPlayStyle::FirstGame})
	{
		Jazz2::FPlayWorld World = Tests::LevelWith(Game, "castle1", Jazz, EPlayStyle::SecondGame, Whose);
		for (int32 Weapon = 1; Weapon <= ArmCount; ++Weapon)
		{
			for (const int32 Shots : {0, 2})
			{
				CAPTURE(static_cast<int32>(Whose), Weapon, Shots);
				const int32 Found = Shots * (Weapon == Toaster ? FlamesOfShot : 1);
				World.Endless = {};
				World.Endless.Turn(static_cast<EArm>(Weapon - 1));
				Tests::FSecondVisit Visit(World, Jazz2::Character::Spaz);
				Visit.Step({}, 150);
				Visit.Player().Weapon = Weapon;
				Visit.Player().Ammo[static_cast<std::size_t>(Weapon)] = Found;
				int32 Fired = 0;
				for (int32 Press = 0; Press < Presses; ++Press)
				{
					Visit.Step({.bFire = true}, 2);
					Fired += std::ranges::any_of(Visit.State->Objects,
						[](const Jazz2::FObject& Object)
						{ return Object.Behaviour != Jazz2::EBehaviour::None && (Object.Class == Jazz2::ObjectClass::Shot || Object.Behaviour == Jazz2::EBehaviour::Tnt); });
					// Until the last one is gone.
					Visit.Step({}, Weapon == Tnt ? 300 : 200);
				}
				CHECK(Fired == Presses);
				CHECK(Visit.Player().Weapon == Weapon);
				CHECK(Visit.Player().Ammo[static_cast<std::size_t>(Weapon)] == Found);
				World.Endless = {};
				Visit.Step({.bFire = true}, 2);
				Visit.Step({}, 60);
				CHECK(Visit.Player().Weapon == (Shots != 0 ? Weapon : 0));
			}
		}
	}
}

TEST_CASE("The games' own recordings go by what the levels give, whatever has no end or goes on firing", "[Jazz1][Jazz2][Shell][Arms]")
{
	const EEdition Edition = GENERATE(EEdition::Jazz1, EEdition::Jazz2);
	CARROTUS_REQUIRE_EDITION(Folder, Edition);
	constexpr int32 LongWait = 8000;
	constexpr int32 Steps = 900;
	const auto Watch = [Edition](const FArmSet& Endless, EAutoFire AutoFire)
	{
		Tests::FMadeUpHost Host;
		Host.Chosen.Finished = {true, true};
		Host.Chosen.Styles.EndlessInFirstGame = Endless;
		Host.Chosen.Styles.EndlessInSecondGame = Endless;
		Host.Chosen.Rules.AutoFire = AutoFire;
		const FInstalledEdition& Installed = *Tests::PlayerGames().Find(Edition);
		TResult<std::unique_ptr<IGameShell>> Shell = Edition == EEdition::Jazz1 ? Jazz1::FShell::Open(Installed, Host) : Jazz2::FShell::Open(Installed, Host);
		REQUIRE(Shell);
		Tests::FShellRun Run(std::move(Shell.Value()), Host);
		REQUIRE(Tests::WaitFor(Run, [&] { return Tests::ShowsLevel(Run); }, LongWait));
		std::vector<int32> Places;
		for (int32 Step = 0; Step < Steps; ++Step)
		{
			Run.Step();
			for (const FFrameItem& Item : Run.Game->Latest().Items)
			{
				Places.push_back(Item.X + Item.Source.X);
				Places.push_back(Item.Y + Item.Source.Y);
			}
		}
		return Places;
	};
	const bool bIsSame = Watch({}, EAutoFire::Off) == Watch(AllArms(), EAutoFire::Rapid);
	CHECK(bIsSame);
}

TEST_CASE("The first game's panel shows in the second that a weapon has no end", "[Jazz1][Jazz2][Hud][Arms]")
{
	CARROTUS_REQUIRE_EDITION(FirstFolder, EEdition::Jazz1);
	CARROTUS_REQUIRE_EDITION(Folder, EEdition::Jazz2);
	constexpr int32 AfterGreeting = 500;
	Tests::FMadeUpHost Host;
	Host.Lent = {*Tests::PlayerGames().Find(EEdition::Jazz1), *Tests::PlayerGames().Find(EEdition::Jazz2)};
	Host.Chosen.Display.SecondHud = EHud::FirstGame;
	Host.Chosen.Styles.EndlessInSecondGame.Turn(EArm::Ice);
	Tests::FShellRun Run = Tests::OpenJazz2(Host, Jazz2::FStartAt{.Level = "castle1n.j2l"}, {2560, 1440});
	Tests::EnterLevel(Run);
	Run.Step(AfterGreeting);
	/** The glyphs of the ammunition's place, where the sign is one of two. */
	const auto Ammo = [&Run]
	{
		constexpr int32 FirstColumn = 224;
		constexpr int32 LastColumn = 240;
		constexpr int32 DigitRow = 48;
		const FFrame& Frame = Run.Game->Latest();
		std::vector<int32> Glyphs;
		for (const FFrameItem& Item : Frame.Items)
		{
			if (Item.Source.Y == DigitRow && Item.Layer + 1 == static_cast<int32>(Frame.Layers.size()) && Item.X >= FirstColumn * Frame.PartsOfPixel && Item.X <= LastColumn * Frame.PartsOfPixel)
			{
				Glyphs.push_back(Item.Source.X);
			}
		}
		return Glyphs;
	};
	const std::vector<int32> Blaster = Ammo();
	REQUIRE_FALSE(Blaster.empty());
	// Nothing was found of the bouncer, so that it cannot be taken.
	Run.Tap("Two", 30);
	CHECK(Ammo() == Blaster);
	Run.Tap("Three", 30);
	CHECK(Ammo() == Blaster);
	Host.Chosen.Styles.EndlessInSecondGame = {};
	Run.Step(4);
	CHECK(Ammo() != Blaster);
}
