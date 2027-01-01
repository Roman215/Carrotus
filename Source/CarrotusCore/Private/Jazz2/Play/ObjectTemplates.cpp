#include "Jazz2/Play/Objects.h"

#include <algorithm>
#include <iterator>

namespace Carrotus::Jazz2
{
	namespace
	{
		using namespace ObjectClass;
		using namespace ObjectTrait;

		constexpr uint8 Ammo = AnimationSet::Ammo;
		constexpr uint8 Pickups = AnimationSet::Pickups;
		constexpr uint8 NoPictures = 0xff;

		/** An animation by its set, as the numbers of all together are known only when a level's sets are loaded. */
		struct FAnimationName
		{
			uint8 Set = NoPictures;
			uint8 Number = 0;
		};

		struct FRow
		{
			uint8 Number = 0;
			FAnimationName Shown;
			/** When it is defeated. */
			FAnimationName Last;
			FObject Object;
			/** Of a shot that flies upwards. */
			FAnimationName Upwards = {};
		};

		constexpr uint8 Foe = Sought | SetsOffTnt;

		constexpr FAnimationName Smoke{Ammo, 0x50};
		constexpr FAnimationName Fire{Ammo, 0x51};
		constexpr FAnimationName Glitter{Pickups, 0x56};

		constexpr FRow MakePickup(uint8 Number, FAnimationName Shown, uint16 Points, uint8 Class = Pickup)
		{
			return {Number, Shown, Glitter, {.Points = Points, .Behaviour = EBehaviour::Pickup, .Class = Class, .Direction = 1}};
		}

		constexpr FRow MakeFood(uint8 Number, uint8 Animation)
		{
			return MakePickup(Number, {Pickups, Animation}, 50);
		}

		constexpr FRow MakeGem(uint8 Number, uint8 Animation, uint16 Points, int32 Kind)
		{
			FRow Row = MakePickup(Number, {Pickups, Animation}, Points);
			Row.Object.Own[2] = Kind;
			Row.Object.Traits = Untouched;
			return Row;
		}

		constexpr FRow MakeAmmo(uint8 Number, uint8 Animation, int32 Weapon)
		{
			FRow Row = MakePickup(Number, {Ammo, Animation}, 100);
			Row.Object.Own[5] = Weapon;
			return Row;
		}

		constexpr FRow MakeEnemy(uint8 Number, EBehaviour Behaviour, uint8 Set, uint8 Animation, int8 Health, uint16 Points, FAnimationName Last, int32 SpeedX = 0)
		{
			return {Number, {Set, Animation}, Last, {.SpeedX = SpeedX, .SecondAnimation = Set, .Points = Points, .Behaviour = Behaviour, .Class = Foe, .Health = Health}};
		}

		constexpr FRow Rows[] = {
			// Shots
			{Thing::Blaster, {Ammo, 0x11}, {Ammo, 0x50}, {.SpeedX = 0x60000, .AccelerationX = 0x2000, .Own = {1, 0, 0, 0, 0, 1}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 2, .Range = 35}, {Ammo, 0x15}},
			{Thing::Bouncer, {Ammo, 0x17}, {Ammo, 0x04}, {.SpeedX = 0x50000, .SpeedY = 0x10000, .AccelerationX = 0x4000, .AccelerationY = 0x1770, .Own = {1, 0, 0, 0, 0, 2}, .Behaviour = EBehaviour::Bouncer, .Class = Shot, .LightType = 2, .Range = 105}, {Ammo, 0x17}},
			{Thing::Ice, {Ammo, 0x1b}, {Ammo, 0x52}, {.SpeedX = 0x60000, .AccelerationX = 0x2000, .Own = {2, 0, 0, 0, 0, 3}, .Behaviour = EBehaviour::Shot, .Class = Shot, .Frozen = 0xc8, .LightType = 2, .Range = 35}, {Ammo, 0x1f}},
			{Thing::Seeker, {Ammo, 0x25}, {Ammo, 0x05}, {.SpeedX = 0x20000, .AccelerationX = 0x4000, .AccelerationY = 0x100, .Own = {2, 0, 0, 0, 0, 4}, .Behaviour = EBehaviour::Seeker, .Class = Shot, .LightType = 2, .Range = 140}, {Ammo, 0x26}},
			{Thing::Rocket, {Ammo, 0x2d}, {Ammo, 0x03}, {.SpeedX = 0x10000, .AccelerationX = 0x3000, .Own = {2, 0, 0, 0, 0, 5}, .Behaviour = EBehaviour::Rocket, .Class = Shot, .LightType = 2, .Range = 40}, {Ammo, 0x35}},
			{Thing::Flame, {Ammo, 0x37}, {}, {.SpeedX = 0x40000, .AccelerationX = 0x2000, .Own = {1, 0, 0, 0, 0, 6, 0, 0, 2}, .Behaviour = EBehaviour::Flame, .Class = Shot, .Range = 35}, {Ammo, 0x37}},
			{Thing::Pepper, {Ammo, 0x3c}, {Ammo, 0x50}, {.SpeedX = 0x20000, .AccelerationX = 0x2000, .Own = {2, 0, 0, 0, 0, 8}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 2, .Range = 35}, {Ammo, 0x40}},
			{Thing::Electro, {Ammo, 0x51}, {}, {.SpeedX = 0x40000, .Own = {1, 0, 0, 0, 0, 0, 0, 0, 2}, .Behaviour = EBehaviour::Electro, .Class = Shot, .LightType = 2, .Range = 35}, {Ammo, 0x51}},
			{Thing::PoweredBlaster, {Ammo, 0x14}, {Ammo, 0x50}, {.SpeedX = 0x70000, .AccelerationX = 0x3000, .Own = {2, 0, 0, 0, 0, 1, 0, 0, 8}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 1, .Range = 30}, {Ammo, 0x16}},
			{Thing::PoweredBouncer, {Ammo, 0x1a}, {Ammo, 0x04}, {.SpeedX = 0x50000, .SpeedY = 0x10000, .AccelerationX = 0x4000, .AccelerationY = 0x1770, .Own = {2, 0, 0, 0, 0, 2, 0, 0, 8}, .Behaviour = EBehaviour::PoweredBouncer, .Class = Shot, .LightType = 2, .Range = 105}, {Ammo, 0x1a}},
			{Thing::PoweredIce, {Ammo, 0x1e}, {Ammo, 0x52}, {.SpeedX = 0x70000, .AccelerationX = 0x3000, .Own = {2, 0, 0, 0, 0, 3, 0, 0, 8}, .Behaviour = EBehaviour::PoweredIce, .Class = Shot, .Frozen = 0xfe, .LightType = 2, .Range = 30}, {Ammo, 0x20}},
			{Thing::PoweredSeeker, {Ammo, 0x2a}, {Ammo, 0x05}, {.SpeedX = 0x18000, .AccelerationX = 0x4000, .AccelerationY = 0x100, .Own = {3, 0, 0, 0, 0, 4, 0, 0, 8}, .Behaviour = EBehaviour::Seeker, .Class = Shot, .LightType = 2, .Range = 140}, {Ammo, 0x2b}},
			{Thing::PoweredRocket, {Ammo, 0x32}, {Ammo, 0x03}, {.SpeedX = 0x18000, .AccelerationX = 0x3000, .Own = {2, 0, 0, 0, 0, 5, 0, 0, 8}, .Behaviour = EBehaviour::Rocket, .Class = Shot, .LightType = 2, .Range = 35}, {Ammo, 0x33}},
			{Thing::PoweredFlame, {Ammo, 0x3a}, {}, {.SpeedX = 0x40000, .AccelerationX = 0x2000, .Own = {1, 0, 0, 0, 0, 6, 0, 0, 0xa}, .Behaviour = EBehaviour::Flame, .Class = Shot, .Range = 35}, {Ammo, 0x3a}},
			{Thing::PoweredPepper, {Ammo, 0x3f}, {Ammo, 0x50}, {.SpeedX = 0x40000, .AccelerationX = 0x4000, .Own = {3, 0, 0, 0, 0, 8, 0, 0, 8}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 1, .Range = 35}, {Ammo, 0x41}},
			{Thing::PoweredElectro, {Ammo, 0x51}, {}, {.SpeedX = 0x40000, .Own = {1, 0, 0, 0, 0, 0, 0, 0, 2}, .Behaviour = EBehaviour::Electro, .Class = Shot, .LightType = 2, .Range = 35}, {Ammo, 0x51}},
			{Thing::FireBall, {Ammo, 0x0e}, {}, {.SpeedX = 0x20000, .AccelerationX = 0x2000, .Own = {3, 0, 0, 0, 0, 6, 0, 0, 2}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 2, .Range = 46}},
			{Thing::WaterBall, {Ammo, 0x08}, {}, {.SpeedX = 0x20000, .AccelerationX = 0x2000, .Own = {1, 0, 0, 0, 0, 1, 0, 0, 8}, .Behaviour = EBehaviour::ShieldShot, .Class = Shot, .LightType = 1, .Range = 46}},
			{Thing::PlasmaBall, {Ammo, 0x0b}, {}, {.SpeedX = 0x20000, .AccelerationX = 0x2000, .Own = {3, 0, 0, 0, 0, 1, 0, 0, 8}, .Behaviour = EBehaviour::Shot, .Class = Shot, .LightType = 1, .Range = 46}},
			{Thing::LaserBeam, {}, {}, {.SpeedX = 0x100000, .AccelerationX = 0x40000, .Own = {8, 0, 0, 0, 0, 8, 0, 0, 0xe}, .Behaviour = EBehaviour::Lightning, .Class = Shot, .LightType = 6, .Light = 127}},

			// What play makes itself
			{Thing::SwayingPiece, {0x14, 0x06}, {}, {.SpeedX = 0x10000, .SpeedY = -0x8000, .AccelerationY = -0x100, .SecondAnimation = 0x14, .Behaviour = EBehaviour::SwayingPiece, .Class = Target, .Traits = Untouched}},
			{Thing::Splinter, {}, {}, {.Behaviour = EBehaviour::IceShard, .Class = Scrap}},
			{Thing::Effect, {}, {}, {.Behaviour = EBehaviour::Effect, .Class = Scrap, .LightType = 1}},
			{Thing::LandingPiece, {}, {}, {.Behaviour = EBehaviour::LandingPiece, .Class = Scrap}},
			{Thing::ThrownPickup, {Pickups, 0x23}, {Pickups, 0x56}, {.Counter = 0x230, .Own = {0, 0, 1}, .Points = 100, .Behaviour = EBehaviour::ThrownPickup, .Class = Pickup, .Traits = Untouched, .Direction = 1}},
			{Thing::UterusBall, {0x69, 0x06}, {Ammo, 0x07}, {.SecondAnimation = 0x69, .Behaviour = EBehaviour::UterusBall, .Class = Target | Foe, .Health = 3}},
			{Thing::BirdCompanion, {}, {0x08, 0x05}, {.Own = {0, 0, -1}, .SecondAnimation = 0x08, .Behaviour = EBehaviour::BirdCompanion, .Class = Target, .Traits = Untouched | NeverFreezes | Blastproof, .LightType = 2, .Health = 127, .Direction = 1}},
			{Thing::Breath, {0x16, 0x01}, {}, {.Behaviour = EBehaviour::AirBubble, .Class = Target, .Traits = Untouched | NeverFreezes, .Health = 1}},

			// Things to take
			MakeAmmo(Thing::IceAmmo, 0x1d, 2),
			MakeAmmo(Thing::BouncerAmmo, 0x19, 1),
			MakeAmmo(Thing::SeekerAmmo, 0x22, 3),
			MakeAmmo(Thing::RocketAmmo, 0x31, 4),
			{Thing::FlameAmmo, {Ammo, 0x39}, {Pickups, 0x56}, {.Own = {0, 0, 0, 0, 0, 5}, .Points = 100, .Behaviour = EBehaviour::Pickup, .Class = Pickup}},
			MakeAmmo(Thing::TntAmmo, 0x3b, 6),
			MakeAmmo(Thing::PepperAmmo, 0x3e, 7),
			MakeAmmo(Thing::ElectroAmmo, 0x44, 8),
			MakePickup(Thing::SilverCoin, {Pickups, 0x54}, 500),
			MakePickup(Thing::GoldCoin, {Pickups, 0x25}, 1000),
			MakePickup(Thing::FastFire, {Pickups, 0x1d}, 200),
			MakeGem(Thing::RedGem, 0x23, 100, 1),
			MakeGem(Thing::GreenGem, 0x23, 500, 2),
			MakeGem(Thing::BlueGem, 0x23, 1000, 3),
			MakeGem(Thing::PurpleGem, 0x23, 100, 4),
			MakePickup(Thing::Carrot, {Pickups, 0x15}, 200),
			MakePickup(Thing::FullEnergy, {Pickups, 0x52}, 500),
			MakePickup(Thing::FastFeet, {Pickups, 0x21}, 0, Pickup | SetsOffTnt),
			{Thing::ExtraLife, {Pickups, 0x00}, {Pickups, 0x56}, {.Points = 2000, .Behaviour = EBehaviour::Pickup, .Class = Pickup | SetsOffTnt, .LightType = 7}},
			MakePickup(Thing::Invincibility, {Pickups, 0x48}, 500, Pickup | SetsOffTnt),
			MakePickup(Thing::ExtraTime, {Pickups, 0x57}, 0, Pickup | SetsOffTnt),
			MakePickup(Thing::FreezeEnemies, {Pickups, 0x2a}, 0, Pickup | SetsOffTnt),
			MakePickup(Thing::FlyCarrot, {Pickups, 0x28}, 300),
			MakeGem(Thing::RedSquareGem, 0x16, 100, 1),
			MakeGem(Thing::GreenSquareGem, 0x16, 500, 2),
			MakeGem(Thing::BlueSquareGem, 0x16, 1000, 3),
			MakePickup(Thing::Stopwatch, {Pickups, 0x57}, 0),

			// Food
			MakeFood(Thing::Apple, 0x01),
			{Thing::Banana, {Pickups, 0x02}, Glitter, {.Points = 50, .Behaviour = EBehaviour::Pickup, .Class = Pickup, .Direction = 1, .Range = 35}},
			MakeFood(Thing::Cherry, 0x10),
			MakeFood(Thing::Orange, 0x47),
			MakeFood(Thing::Pear, 0x4a),
			MakeFood(Thing::Pretzel, 0x4f),
			MakeFood(Thing::Strawberry, 0x51),
			MakeFood(Thing::Lemon, 0x30),
			MakeFood(Thing::Lime, 0x32),
			MakeFood(Thing::Thing, 0x59),
			MakeFood(Thing::Watermelon, 0x5c),
			MakeFood(Thing::Peach, 0x49),
			MakeFood(Thing::Grapes, 0x26),
			MakeFood(Thing::Lettuce, 0x31),
			MakeFood(Thing::Eggplant, 0x1a),
			MakeFood(Thing::Cucumber, 0x17),
			MakeFood(Thing::SoftDrink, 0x14),
			MakeFood(Thing::SodaPop, 0x4b),
			MakeFood(Thing::Milk, 0x35),
			MakeFood(Thing::Pie, 0x4c),
			MakeFood(Thing::Cake, 0x0c),
			MakeFood(Thing::Donut, 0x19),
			MakeFood(Thing::Cupcake, 0x18),
			MakeFood(Thing::Chips, 0x12),
			MakeFood(Thing::Candy, 0x0d),
			MakeFood(Thing::ChocolateBar, 0x13),
			MakeFood(Thing::IceCream, 0x2b),
			MakeFood(Thing::Burger, 0x0b),
			MakeFood(Thing::Pizza, 0x4d),
			MakeFood(Thing::Fries, 0x20),
			MakeFood(Thing::ChickenLeg, 0x11),
			MakeFood(Thing::Sandwich, 0x50),
			MakeFood(Thing::Taco, 0x58),
			MakeFood(Thing::Weenie, 0x5b),
			MakeFood(Thing::Ham, 0x27),
			MakeFood(Thing::Cheese, 0x0f),

			// Enemies
			MakeEnemy(Thing::TufTurtle, EBehaviour::WalkingEnemy, 0x66, 0, 4, 500, Fire, Pixel),
			MakeEnemy(Thing::LabRat, EBehaviour::LabRat, 0x3b, 2, 1, 200, Smoke, Pixel),
			MakeEnemy(Thing::Dragon, EBehaviour::Dragon, 0x20, 1, 1, 200, Smoke),
			MakeEnemy(Thing::Lizard, EBehaviour::WalkingEnemy, 0x3c, 4, 1, 100, Smoke, Pixel),
			MakeEnemy(Thing::Bee, EBehaviour::Bee, 0x0f, 0, 1, 200, Smoke),
			MakeEnemy(Thing::Rapier, EBehaviour::Rapier, 0x4c, 2, 2, 300, Smoke),
			MakeEnemy(Thing::Sparks, EBehaviour::Sparks, 0x58, 0, 1, 100, Smoke),
			MakeEnemy(Thing::Bat, EBehaviour::Bat, 0x01, 1, 1, 100, Smoke),
			MakeEnemy(Thing::Sucker, EBehaviour::Sucker, 0x63, 6, 4, 100, Smoke, Pixel),
			MakeEnemy(Thing::Hatter, EBehaviour::Hatter, 0x34, 4, 3, 200, Fire, Pixel),
			MakeEnemy(Thing::Helmut, EBehaviour::Helmut, 0x35, 1, 1, 100, Smoke, Pixel),
			MakeEnemy(Thing::Demon, EBehaviour::Demon, 0x18, 2, 2, 100, Fire, Pixel),
			MakeEnemy(Thing::DragonFly, EBehaviour::DragonFly, 0x1f, 0, 1, 200, Smoke),
			MakeEnemy(Thing::Monkey, EBehaviour::Monkey, 0x43, 6, 3, 200, Smoke),
			MakeEnemy(Thing::FatChick, EBehaviour::FatChick, 0x29, 1, 3, 200, Smoke, Pixel),
			MakeEnemy(Thing::Fish, EBehaviour::Fish, 0x2b, 1, 1, 100, Smoke),
			MakeEnemy(Thing::Raven, EBehaviour::Raven, 0x4d, 1, 2, 300, Smoke),
			MakeEnemy(Thing::Crab, EBehaviour::Crab, 0x69, 7, 3, 300, Fire, Pixel),
			MakeEnemy(Thing::Bees, EBehaviour::Idle, 0x03, 0, 1, 100, Smoke),
			MakeEnemy(Thing::BeeBoy, EBehaviour::BeeBoy, 0x02, 0, 1, 200, Smoke),
			MakeEnemy(Thing::TweedleBoss, EBehaviour::TweedleBoss, 0x68, 6, 100, 2000, Smoke),
			MakeEnemy(Thing::XmasLizard, EBehaviour::WalkingEnemy, 0x72, 4, 1, 100, Smoke, Pixel),
			MakeEnemy(Thing::XmasSparks, EBehaviour::Sparks, 0x75, 0, 2, 100, Smoke),

			// Everything else
			{Thing::TurtleShell, {0x67, 0x04}, {}, {.SecondAnimation = 0x67, .Points = 100, .Behaviour = EBehaviour::TurtleShell, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Health = 2}},
			{Thing::SwingingVine, {0x6a, 0x00}, {}, {.SecondAnimation = 0x6a, .Behaviour = EBehaviour::SwingingVine, .Class = Target, .Traits = Untouched, .Direction = 1}},
			{Thing::Bomb, {Ammo, 0x01}, {Ammo, 0x51}, {.Behaviour = EBehaviour::Bomb, .Class = Target, .LightType = 2, .Direction = 1, .Range = 105}},
			{Thing::AmmoCrate, {Pickups, 0x05}, {}, {.Own = {0, 1}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 2, .Direction = 1}},
			{Thing::CarrotCrate, {Pickups, 0x05}, {}, {.Own = {0, 2}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 2, .Direction = 1}},
			{Thing::LifeCrate, {Pickups, 0x05}, {}, {.Own = {0, 3}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 2, .Direction = 1}},
			{Thing::GemBarrel, {Pickups, 0x03}, {}, {.Own = {0, -1}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Direction = 1}},
			{Thing::CarrotBarrel, {Pickups, 0x03}, {}, {.Own = {0, 2}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Direction = 1}},
			{Thing::LifeBarrel, {Pickups, 0x03}, {}, {.Own = {0, 3}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Direction = 1}},
			{Thing::BombCrate, {Pickups, 0x05}, {}, {.Own = {0, 5}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 5, .Direction = 1}},
			{Thing::IceBox, {Pickups, 0x37}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0x21, 2}, .Points = 300, .Behaviour = EBehaviour::AmmoCrate, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::BouncerBox, {Pickups, 0x36}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0x22, 1}, .Points = 300, .Behaviour = EBehaviour::AmmoCrate, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::SeekerBox, {Pickups, 0x38}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0x23, 3}, .Points = 300, .Behaviour = EBehaviour::AmmoCrate, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::RocketBox, {Pickups, 0x39}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0x24, 4}, .Points = 300, .Behaviour = EBehaviour::AmmoCrate, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::FlameBox, {Pickups, 0x3a}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0x25, 5}, .Points = 300, .Behaviour = EBehaviour::AmmoCrate, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::Tnt, {Ammo, 0x3b}, {Ammo, 0x4d}, {.Own = {0, 0, 0, 0, 0, 7}, .Behaviour = EBehaviour::Tnt, .Class = Target, .LightType = 1, .Health = 1, .Range = 255}},
			{Thing::Airboard, {}, {}, {.Behaviour = EBehaviour::Airboard, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::FrozenSpring, {0x60, 0x05}, {}, {.SpeedY = -0x180000, .Behaviour = EBehaviour::Spring, .Class = Target, .Frozen = 0xff, .Traits = HasOwnHits | Blastproof}},
			{Thing::SpringCrate, {Pickups, 0x05}, {}, {.Own = {0, 4}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 5, .Direction = 1}},
			{Thing::SuperRedGem, {Pickups, 0x22}, {Pickups, 0x56}, {.Own = {0, 0, 1}, .Behaviour = EBehaviour::SuperRedGem, .Class = Target, .Traits = NeverFreezes, .Health = 2, .Direction = 1}},
			{Thing::CagedBird, {}, {}, {.Own = {0, 0, -1}, .SecondAnimation = 0x08, .Points = 300, .Behaviour = EBehaviour::CagedBird, .Class = Target | SetsOffTnt, .LightType = 2, .Health = 127, .Direction = 1}},
			{Thing::AmmoBarrel, {Pickups, 0x03}, {}, {.Own = {0, 1}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Direction = 1}},
			{Thing::GemCrate, {Pickups, 0x05}, {}, {.Own = {0, -1}, .Points = 100, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Health = 2, .Direction = 1}},
			{Thing::Morph, {Pickups, 0x46}, {Ammo, 0x47}, {.Behaviour = EBehaviour::Monitor, .Class = Target | SetsOffTnt, .Health = 1, .Direction = 1}},
			{Thing::FireShield, {Pickups, 0x1f}, {Ammo, 0x47}, {.Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target | SetsOffTnt, .Health = 1, .Direction = 1}},
			{Thing::WaterShield, {Pickups, 0x0a}, {Ammo, 0x47}, {.Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target | SetsOffTnt, .Health = 1, .Direction = 1}},
			{Thing::LightningShield, {Pickups, 0x33}, {Ammo, 0x47}, {.Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target | SetsOffTnt, .Health = 1, .Direction = 1}},
			{Thing::EndSign, {Pickups, 0x1c}, {}, {.Behaviour = EBehaviour::EndSign, .Class = Target, .Traits = NeverFreezes, .Health = 1}},
			{Thing::SaveSign, {Pickups, 0x0e}, {}, {.Behaviour = EBehaviour::SaveSign, .Class = Target, .Traits = NeverFreezes, .Direction = 1}},
			{Thing::BonusSign, {0x0b, 0x01}, {}, {.SecondAnimation = 0x0b, .Behaviour = EBehaviour::BonusSign, .Class = Target | SetsOffTnt, .Traits = NeverFreezes, .Direction = 1}},
			{Thing::RedSpring, {0x60, 0x07}, {}, {.SpeedY = -0x100000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | Blastproof}},
			{Thing::GreenSpring, {0x60, 0x05}, {}, {.SpeedY = -0x180000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | Blastproof}},
			{Thing::BlueSpring, {0x60, 0x00}, {}, {.SpeedY = -0x200000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | Blastproof}},
			{Thing::RedSideSpring, {0x60, 0x08}, {}, {.SpeedX = 0x100000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | ThrowsBack | Blastproof}},
			{Thing::GreenSideSpring, {0x60, 0x06}, {}, {.SpeedX = 0x180000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | ThrowsBack | Blastproof}},
			{Thing::BlueSideSpring, {0x60, 0x01}, {}, {.SpeedX = 0x200000, .Behaviour = EBehaviour::Spring, .Class = Target, .Traits = Untouched | ThrowsBack | Blastproof}},
			{Thing::BirdMorph, {Pickups, 0x44}, {Ammo, 0x47}, {.Behaviour = EBehaviour::Monitor, .Class = Target | SetsOffTnt, .Health = 1, .Direction = 1}},
			{Thing::TriggerCrate, {Pickups, 0x34}, {}, {.Own = {0, 6}, .Points = 250, .Behaviour = EBehaviour::Crate, .Class = Target | SetsOffTnt, .Traits = HasOwnHits, .Direction = 1}},
			{Thing::TufBoss, {0x65, 0x05}, {Ammo, 0x50}, {.SpeedX = 0x18000, .SecondAnimation = 0x65, .Points = 5000, .Behaviour = EBehaviour::TufBoss, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 100}},
			{Thing::Caterpillar, {0x14, 0x03}, {}, {.SecondAnimation = 0x14, .Behaviour = EBehaviour::Caterpillar, .Class = Target, .Health = 127}},
			{Thing::Cheshire1, {0x12, 0x02}, {Ammo, 0x51}, {.SecondAnimation = 0x12, .Behaviour = EBehaviour::Cheshire1, .Class = Target, .Traits = Untouched}},
			{Thing::Cheshire2, {0x13, 0x02}, {Ammo, 0x51}, {.SecondAnimation = 0x13, .Behaviour = EBehaviour::Cheshire2, .Class = Target, .Traits = Untouched}},
			{Thing::BilsyBoss, {0x07, 0x04}, {Ammo, 0x50}, {.SecondAnimation = 0x07, .Points = 3000, .Behaviour = EBehaviour::BilsyBoss, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 120}},
			{Thing::Skeleton, {0x53, 0x02}, {Ammo, 0x51}, {.SpeedX = 0x10000, .SecondAnimation = 0x53, .Points = 200, .Behaviour = EBehaviour::Skeleton, .Class = Target | Foe, .Health = 3}},
			{Thing::DoggyDogg, {0x1d, 0x01}, {Ammo, 0x51}, {.SpeedX = 0x10000, .SecondAnimation = 0x1d, .Points = 200, .Behaviour = EBehaviour::DoggyDogg, .Class = Target | Foe, .Health = 3}},
			{Thing::Turtle, {0x67, 0x07}, {Ammo, 0x51}, {.SpeedX = 0x10000, .SecondAnimation = 0x67, .Points = 100, .Behaviour = EBehaviour::Turtle, .Class = Target | Foe, .Health = 1}},
			{Thing::Fencer, {0x2a, 0x01}, {Ammo, 0x50}, {.SecondAnimation = 0x2a, .Points = 400, .Behaviour = EBehaviour::Fencer, .Class = Target | Foe, .Health = 3}},
			{Thing::Moth, {0x44, 0x03}, {}, {.SecondAnimation = 0x44, .Behaviour = EBehaviour::Moth, .Class = Target, .Traits = Untouched}},
			{Thing::Steam, {0x61, 0x00}, {}, {.SecondAnimation = 0x61, .Behaviour = EBehaviour::Steam, .Class = Target | SetsOffTnt, .Traits = Untouched}},
			{Thing::RotatingRock, {0x4f, 0x00}, {}, {.SecondAnimation = 0x4f, .Behaviour = EBehaviour::RotatingRock, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::BlasterPower, {Pickups, 0x3c}, {Ammo, 0x47}, {.Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::BouncerPower, {Pickups, 0x3d}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 1}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::IcePower, {Pickups, 0x3e}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 2}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::SeekerPower, {Pickups, 0x3f}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 3}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::RocketPower, {Pickups, 0x40}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 4}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::FlamePower, {Pickups, 0x41}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 5}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::LeftPaddle, {0x48, 0x04}, {}, {.SecondAnimation = 0x48, .Behaviour = EBehaviour::PinballPaddle, .Class = Paddle, .Traits = Untouched}},
			{Thing::RightPaddle, {0x48, 0x05}, {}, {.SecondAnimation = 0x48, .Behaviour = EBehaviour::PinballPaddle, .Class = Paddle, .Traits = Untouched}},
			{Thing::Bump, {0x48, 0x01}, {}, {.SecondAnimation = 0x48, .Points = 500, .Behaviour = EBehaviour::PinballBump, .Class = Target, .Traits = Untouched}},
			{Thing::CarrotBump, {0x48, 0x03}, {}, {.SecondAnimation = 0x48, .Points = 500, .Behaviour = EBehaviour::PinballBump, .Class = Target, .Traits = Untouched}},
			{Thing::SteadyLight, {}, {}, {.Behaviour = EBehaviour::SteadyLight, .Class = Target, .Traits = Untouched, .LightType = 3, .Light = 20}},
			{Thing::PulsingLight, {}, {}, {.Behaviour = EBehaviour::PulsingLight, .Class = Target, .Traits = Untouched, .LightType = 3}},
			{Thing::FlickeringLight, {}, {}, {.Behaviour = EBehaviour::FlickeringLight, .Class = Target, .Traits = Untouched, .LightType = 4}},
			{Thing::QueenBoss, {0x4b, 0x03}, {}, {.SecondAnimation = 0x4b, .Points = 2000, .Behaviour = EBehaviour::QueenBoss, .Class = Target | Foe, .Traits = HasOwnHits | NeverFreezes, .Health = 100}},
			{Thing::FloatingSucker, {0x63, 0x04}, {Ammo, 0x50}, {.SpeedX = 0x10000, .SecondAnimation = 0x63, .Points = 200, .Behaviour = EBehaviour::FloatingSucker, .Class = Target | Foe, .Health = 4}},
			{Thing::Bridge, {}, {}, {.SecondAnimation = 0x0d, .Behaviour = EBehaviour::Bridge, .Class = Target | NeverSleeps, .Traits = Untouched | NeverFreezes}},
			{Thing::FloatLizard, {0x3c, 0x02}, {Ammo, 0x50}, {.SpeedX = 0x10000, .SecondAnimation = 0x3c, .Points = 200, .Behaviour = EBehaviour::FloatLizard, .Class = Target | Foe, .Health = 4}},
			{Thing::StandingMonkey, {0x43, 0x02}, {Ammo, 0x50}, {.Own = {0, 0, 0, 0, 0, 1}, .SecondAnimation = 0x43, .Points = 300, .Behaviour = EBehaviour::Monkey, .Class = Foe, .Health = 3}},
			{Thing::ShotScenery, {0x19, 0x00}, {}, {.SecondAnimation = 0x19, .Points = 50, .Behaviour = EBehaviour::DestructibleScenery, .Class = Target | SetsOffTnt, .Traits = HasOwnHits}},
			{Thing::BombScenery, {0x19, 0x00}, {}, {.SecondAnimation = 0x19, .Points = 200, .Behaviour = EBehaviour::DestructibleScenery, .Class = Target | SetsOffTnt, .Traits = HasOwnHits}},
			{Thing::CollapsingScenery, {0x19, 0x00}, {}, {.SecondAnimation = 0x19, .Behaviour = EBehaviour::DestructibleScenery, .Class = Target | SetsOffTnt, .Traits = HasOwnHits}},
			{Thing::StompScenery, {0x19, 0x00}, {}, {.SecondAnimation = 0x19, .Points = 50, .Behaviour = EBehaviour::DestructibleScenery, .Class = Target | SetsOffTnt, .Traits = HasOwnHits}},
			{Thing::GemStomp, {0x19, 0x00}, {}, {.SecondAnimation = 0x19, .Behaviour = EBehaviour::GemStomp, .Class = Target | SetsOffTnt, .Traits = Untouched}},
			{Thing::TubeTurtle, {0x64, 0x00}, {Ammo, 0x50}, {.SpeedX = 0x20000, .SecondAnimation = 0x64, .Points = 200, .Behaviour = EBehaviour::TubeTurtle, .Class = Target | Foe, .Health = 2}},
			{Thing::GemRing, {0x31, 0x00}, {}, {.SecondAnimation = 0x31, .Points = 1000, .Behaviour = EBehaviour::GemRing, .Class = Target | SetsOffTnt, .Traits = Untouched}},
			{Thing::SmallTree, {0x54, 0x00}, {}, {.SecondAnimation = 0x54, .Behaviour = EBehaviour::Pole, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::AmbientSound, {}, {}, {.Behaviour = EBehaviour::AmbientSound, .Class = Target}},
			{Thing::Uterus, {0x69, 0x02}, {}, {.SecondAnimation = 0x69, .Points = 3000, .Behaviour = EBehaviour::Uterus, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 100}},
			{Thing::Witch, {0x70, 0x02}, {0x70, 0x01}, {.SecondAnimation = 0x70, .Points = 1000, .Behaviour = EBehaviour::Witch, .Class = Foe, .Health = 30}},
			{Thing::RocketTurtle, {0x50, 0x01}, {Ammo, 0x50}, {.SecondAnimation = 0x50, .Points = 2000, .Behaviour = EBehaviour::RocketTurtle, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 100}},
			{Thing::Bubba, {0x0e, 0x00}, {Ammo, 0x50}, {.SecondAnimation = 0x0e, .Points = 4000, .Behaviour = EBehaviour::Bubba, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 92}},
			{Thing::DevilDevan, {0x1b, 0x08}, {Ammo, 0x50}, {.Own = {0, 0, 0xc8}, .SecondAnimation = 0x1b, .Points = 10000, .Behaviour = EBehaviour::DevilDevan, .Class = Target | Foe, .Traits = HasOwnHits | NeverFreezes, .Health = 100}},
			{Thing::Devan, {0x1a, 0x01}, {}, {.SecondAnimation = 0x1a, .Points = 4000, .Behaviour = EBehaviour::DevanRobot, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 50}},
			{Thing::Robot, {0x4e, 0x03}, {}, {.SpeedX = 0x10000, .SecondAnimation = 0x4e, .Points = 2000, .Behaviour = EBehaviour::RobotBoss, .Class = Target | Foe, .Health = 100}},
			{Thing::CarrotusPole, {0x11, 0x00}, {}, {.SecondAnimation = 0x11, .Behaviour = EBehaviour::Pole, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::PsychPole, {0x4a, 0x00}, {}, {.SecondAnimation = 0x4a, .Behaviour = EBehaviour::Pole, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::DiamondusPole, {0x1c, 0x00}, {}, {.SecondAnimation = 0x1c, .Behaviour = EBehaviour::Pole, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::FruitPlatform, {0x30, 0x00}, {0x30, 0x01}, {.SecondAnimation = 0x30, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::BollyPlatform, {0x0a, 0x00}, {0x0a, 0x01}, {.SecondAnimation = 0x0a, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::GrassPlatform, {0x33, 0x00}, {0x33, 0x01}, {.SecondAnimation = 0x33, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::PinkPlatform, {0x49, 0x00}, {0x49, 0x01}, {.SecondAnimation = 0x49, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::SonicPlatform, {0x57, 0x00}, {0x57, 0x01}, {.SecondAnimation = 0x57, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::SpikePlatform, {0x5f, 0x00}, {0x5f, 0x01}, {.SecondAnimation = 0x5f, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 10}},
			{Thing::SpikeBall, {0x5d, 0x00}, {0x5d, 0x01}, {.SecondAnimation = 0x5d, .Behaviour = EBehaviour::Platform, .Class = Target, .Traits = HasOwnHits, .Health = 8}},
			{Thing::Generator, {}, {}, {.Behaviour = EBehaviour::Generator, .Class = Target, .Traits = HasOwnHits, .Health = 30}},
			{Thing::Eva, {0x26, 0x01}, {}, {.SecondAnimation = 0x26, .Behaviour = EBehaviour::Eva, .Class = Target, .Traits = Untouched | NeverFreezes, .Health = 30}},
			{Thing::Bubbler, {0x16, 0x01}, {}, {.Behaviour = EBehaviour::Bubbler, .Class = Target, .Traits = Untouched | NeverFreezes, .Health = 1}},
			{Thing::TntPower, {}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 6}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::PepperPower, {Pickups, 0x42}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 7}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::ElectroPower, {Pickups, 0x43}, {Ammo, 0x47}, {.Own = {0, 0, 0, 0, 0, 8}, .Points = 1000, .Behaviour = EBehaviour::Monitor, .Class = Target, .Health = 1, .Direction = 1}},
			{Thing::SpikeBall3D, {0x5e, 0x00}, {0x5e, 0x01}, {.SecondAnimation = 0x5e, .Behaviour = EBehaviour::SpikeBall, .Class = Target, .Traits = HasOwnHits, .Health = 8}},
			{Thing::Copter, {0x3c, 0x03}, {Ammo, 0x50}, {.SecondAnimation = 0x3c, .Behaviour = EBehaviour::Copter, .Class = Target | SetsOffTnt, .Traits = Untouched | NeverFreezes | Blastproof, .Health = 4}},
			{Thing::JunglePole, {0x3a, 0x00}, {}, {.SecondAnimation = 0x3a, .Behaviour = EBehaviour::Pole, .Class = Target | NeverSleeps | SetsOffTnt}},
			{Thing::Warp, {}, {}, {.Behaviour = EBehaviour::Warp, .Class = Target, .Traits = Untouched | NeverFreezes | Blastproof, .Direction = 1}},
			{Thing::BigRock, {0x05, 0x00}, {Ammo, 0x51}, {.SecondAnimation = 0x05, .Behaviour = EBehaviour::BigRock, .Class = Target, .Traits = HasOwnHits | Blastproof, .Health = 32, .Direction = 1}},
			{Thing::BigBox, {0x04, 0x00}, {Ammo, 0x51}, {.SecondAnimation = 0x04, .Behaviour = EBehaviour::BigRock, .Class = Target, .Traits = HasOwnHits | Blastproof, .Health = 32, .Direction = 1}},
			{Thing::TriggerScenery, {}, {}, {.Behaviour = EBehaviour::TriggerScenery, .Class = Target, .Traits = HasOwnHits}},
			{Thing::BollyBoss, {0x56, 0x03}, {}, {.SecondAnimation = 0x56, .Points = 3000, .Behaviour = EBehaviour::BollyBoss, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 80}},
			{Thing::Butterfly, {0x10, 0x00}, {}, {.SecondAnimation = 0x10, .Points = 10, .Behaviour = EBehaviour::Butterfly, .Class = Foe, .Health = 1}},
			{Thing::Snow, {}, {}, {.SecondAnimation = 0x55, .Behaviour = EBehaviour::Snow, .Class = Target, .Health = 1}},
			{Thing::HoveringPickup, {Pickups, 0x24}, {Pickups, 0x56}, {.SpeedX = 1, .Behaviour = EBehaviour::HoveringPickup, .Class = Pickup | SetsOffTnt, .Direction = 1}},
			{Thing::FlagBase, {0x2c, 0x07}, {0x2c, 0x07}, {.SecondAnimation = 0x2c, .Points = 2000, .Behaviour = EBehaviour::FlagBase, .Class = Target, .Traits = Untouched | NeverFreezes, .Health = 127}},
			{Thing::XmasTurtle, {0x73, 0x07}, {Ammo, 0x51}, {.SpeedX = 0x10000, .SecondAnimation = 0x73, .Points = 100, .Behaviour = EBehaviour::Turtle, .Class = Target | Foe, .Health = 1}},
			{Thing::XmasFloatLizard, {0x72, 0x02}, {Ammo, 0x50}, {.SpeedX = 0x10000, .SecondAnimation = 0x72, .Points = 200, .Behaviour = EBehaviour::FloatLizard, .Class = Target | Foe, .Health = 4}},
			{Thing::XmasBilsy, {0x71, 0x04}, {Ammo, 0x50}, {.SecondAnimation = 0x71, .Points = 3000, .Behaviour = EBehaviour::BilsyBoss, .Class = Target | Foe, .Traits = HasOwnHits, .Health = 120}},
			{Thing::XmasDoggy, {0x74, 0x01}, {Ammo, 0x51}, {.SpeedX = 0x10000, .SecondAnimation = 0x74, .Points = 200, .Behaviour = EBehaviour::DoggyDogg, .Class = Target | Foe, .Health = 3}},
		};

		uint16 NumberOf(const FPlayWorld& World, FAnimationName Name)
		{
			return Name.Set == NoPictures ? uint16{0} : static_cast<uint16>(World.Bank.First(Name.Set) + Name.Number);
		}
	}

	void MakeTemplates(const FPlayWorld& World, std::span<FObject, 256> Templates)
	{
		for (const FRow& Row : Rows)
		{
			FObject& O = Templates[Row.Number];
			O = Row.Object;
			O.Animation = NumberOf(World, Row.Shown);
			O.LastAnimation = NumberOf(World, Row.Last);
			if (Row.Upwards.Set != NoPictures)
			{
				O.Own[1] = NumberOf(World, Row.Upwards);
			}
		}
		Templates[Thing::Bubba].Health = static_cast<int8>(60 + 32 * World.Difficulty);
		for (std::size_t Number = 0; Number < Templates.size(); ++Number)
		{
			Templates[Number].Number = static_cast<uint8>(Number);
			Templates[Number].Frame = World.Bank.Animation(Templates[Number].Animation).FirstFrame;
		}
	}

	int32 SetOfEvent(int32 Number)
	{
		const auto Row = std::ranges::find(Rows, Number, &FRow::Number);
		return Row == std::end(Rows) ? 0 : Row->Object.SecondAnimation;
	}

	int32 SetOfWarp(int32 Coins)
	{
		switch (Coins)
		{
		case 10:
			return AnimationSet::WarpForTen;
		case 20:
			return AnimationSet::WarpForTwenty;
		case 50:
			return AnimationSet::WarpForFifty;
		case 100:
			return AnimationSet::WarpForHundred;
		default:
			return 0;
		}
	}
}
